"""Connect from a clean installation of the real desktop client on a disposable host."""
import asyncio
import hashlib
import hmac
import ipaddress
import json
import os
from pathlib import Path
import secrets
import signal
import socket
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from incoming_endpoint import endpoint

DEST = ("192.0.2.77", 42857)
MAC = sys.platform == "darwin"
# VpnOsTunnel's default IPv4 resolvers when change_system_dns is enabled.
TUN_DNS = ("46.243.231.30", "46.243.231.31")


async def serve_probe(reader, writer, key):
    # Only the endpoint's SOCKS forwarding can reach this loopback responder.
    # It accepts one destination and returns a proof for the caller's nonce.
    try:
        async with asyncio.timeout(10):
            version, count = await reader.readexactly(2)
            assert version == 5 and 0 in await reader.readexactly(count)
            writer.write(b"\x05\x00")
            version, command, reserved, addr_type = await reader.readexactly(4)
            assert version == 5 and reserved == 0
            if addr_type == 1:
                host = socket.inet_ntop(socket.AF_INET, await reader.readexactly(4))
            elif addr_type == 4:
                address = ipaddress.IPv6Address(await reader.readexactly(16))
                host = str(address.ipv4_mapped or address)
            elif addr_type == 3:
                size = (await reader.readexactly(1))[0]
                host = (await reader.readexactly(size)).decode("ascii")
            else:
                raise ValueError(f"Unknown SOCKS address type {addr_type}")
            port = int.from_bytes(await reader.readexactly(2), "big")
            if command != 1 or (host, port) != DEST:
                # The OS can also send DNS or adapter probes through the tunnel.
                # This responder serves only our one synthetic TCP destination.
                writer.write(b"\x05\x02\x00\x01" + b"\0" * 6)
                await writer.drain()
                return
            writer.write(b"\x05\x00\x00\x01" + b"\0" * 6)
            nonce = await reader.readexactly(32)
            writer.write(hmac.digest(key, nonce, hashlib.sha256))
            await writer.drain()
    finally:
        writer.close()
        await writer.wait_closed()


def connection_config(cert, address, password):
    return ('vpn_mode = "general"\nkillswitch_enabled = false\n'
            f'[endpoint]\nhostname = "vpn.invalid"\naddresses = ["{address}:29443"]\n'
            f'username = "test"\npassword = "{password}"\nupstream_protocol = "http2"\nhas_ipv6 = false\n'
            f'certificate = """{cert.read_text()}"""\n'
            f'[listener.tun]\nchange_system_dns = {"true" if MAC else "false"}\nmtu_size = 1500\n'
            f'included_routes = ["{DEST[0]}/32"]\nexcluded_routes = []\n')


def seed_profile(cert, address, password):
    base = Path.home() / ("Library/Preferences" if MAC else ".config") / "FreeTunnel/FreeTunnel"
    base.mkdir(parents=True, exist_ok=True)
    index = base / "configs.json"
    assert not index.exists(), "Desktop probe requires an empty profile"
    profile = base / "probe.toml"
    profile.touch(mode=0o600, exist_ok=False)
    profile.write_text(connection_config(cert, address, password))
    index.write_text(json.dumps([str(profile)]))


async def macos_dns_servers():
    proc = await asyncio.create_subprocess_exec("/usr/sbin/scutil", "--dns", stdout=asyncio.subprocess.PIPE)
    output, _ = await proc.communicate()
    if proc.returncode:
        raise RuntimeError(f"scutil --dns exited with {proc.returncode}")
    # Resolver #1 in the first section is the default, before per-domain and scoped resolvers.
    primary = output.decode().partition("resolver #1\n")[2].split("\n\n", 1)[0]
    return tuple(line.split()[-1] for line in primary.splitlines() if line.lstrip().startswith("nameserver["))


async def initial_macos_dns():
    servers = await macos_dns_servers()
    if not servers or servers == TUN_DNS:
        raise RuntimeError(f"Expected a distinct initial resolver, got {servers}")
    return servers


async def wait_for_macos_dns(expected):
    observed = ()
    try:
        async with asyncio.timeout(30):
            while (observed := await macos_dns_servers()) != expected:
                await asyncio.sleep(.25)
    except TimeoutError as exc:
        raise RuntimeError(f"Expected macOS DNS servers {expected}, last saw {observed}") from exc


async def interface():
    # The Linux reply rules distinguish TCP from UDP. Query the same flow
    # that open_connection sends, rather than relying on iproute2 defaults.
    args = (("/sbin/route", "-n", "get", DEST[0]) if MAC else
            ("ip", "-j", "route", "get", DEST[0], "ipproto", "tcp", "dport", str(DEST[1])))
    process = await asyncio.create_subprocess_exec(*args, stdout=asyncio.subprocess.PIPE)
    output, _ = await process.communicate()
    assert process.returncode == 0
    if MAC:
        return next(line.split()[-1] for line in output.decode().splitlines() if line.strip().startswith("interface:"))
    return json.loads(output)[0]["dev"]


async def tunnel_addresses(interface_name):
    if MAC:
        args = ("/sbin/ifconfig", interface_name)
    else:
        args = ("ip", "-j", "address", "show", "dev", interface_name)
    process = await asyncio.create_subprocess_exec(*args, stdout=asyncio.subprocess.PIPE)
    output, _ = await process.communicate()
    assert process.returncode == 0
    if MAC:
        fields = [line.split() for line in output.decode().splitlines()]
        addresses = [row[1].split("%")[0] for row in fields if row and row[0] in ("inet", "inet6")]
    else:
        addresses = [entry["local"] for entry in json.loads(output)[0]["addr_info"]]
    ipv4 = [ipaddress.IPv4Network(cidr) for cidr in ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")]
    parsed = [ipaddress.ip_address(a) for a in addresses]
    assert any(a.version == 4 and any(a in net for net in ipv4) for a in parsed), addresses
    ula = ipaddress.IPv6Network("fd00::/8")
    return {address for address in parsed if address.version == 6 and address in ula}


async def connect_probe(tunnel):
    # On macOS the route and DNS sometimes appear before the VPN handshake
    # finishes. Retry only an initial refusal on the same tunnel, within the
    # existing 20 s budget. Never retry a failed exchange or a wrong proof.
    for attempt in range(9):
        try:
            return await asyncio.open_connection(*DEST)
        except ConnectionRefusedError:
            if not MAC or attempt == 8:
                raise
            await asyncio.sleep(.25)
            if await interface() != tunnel or await macos_dns_servers() != TUN_DNS:
                raise RuntimeError("VPN route or DNS lost during startup") from None
            print(f"Waiting for VPN handshake, retry {attempt + 1}/8", flush=True)


async def desktop_session(exe, key, direct):
    if MAC:
        original_dns = await initial_macos_dns()
    process = await asyncio.create_subprocess_exec(str(exe), "freetunnel://connect", start_new_session=True)
    try:
        async with asyncio.timeout(150):
            while (tunnel := await interface()) == direct:
                assert process.returncode is None, f"Desktop exited with {process.returncode}"
                await asyncio.sleep(0.25)
        print(f"Route to {DEST[0]} uses {tunnel} (previously {direct})", flush=True)
        addresses = await tunnel_addresses(tunnel)
        if MAC:
            await wait_for_macos_dns(TUN_DNS)
        async with asyncio.timeout(20):
            reader, writer = await connect_probe(tunnel)
            try:
                nonce = secrets.token_bytes(32)
                writer.write(nonce)
                assert hmac.compare_digest(await reader.readexactly(32), hmac.digest(key, nonce, hashlib.sha256))
            finally:
                writer.close()
                await writer.wait_closed()
        disconnect = await asyncio.create_subprocess_exec(str(exe), "freetunnel://disconnect")
        assert await asyncio.wait_for(disconnect.wait(), 20) == 0
        async with asyncio.timeout(30):
            while await interface() != direct:
                await asyncio.sleep(0.25)
        if MAC:
            await wait_for_macos_dns(original_dns)
    finally:
        if process.returncode is None:
            os.killpg(process.pid, signal.SIGTERM)
            await asyncio.wait_for(process.wait(), 15)
    return addresses


async def main(exe):
    disposable = (os.environ.get("RUNNER_ENVIRONMENT") == "github-hosted" or
                  (Path("/.dockerenv").is_file() and os.environ.get("FT_PORTABLE_CONTAINER_TEST") == "1"))
    if os.getuid() == 0 or not disposable:
        raise SystemExit("Run as an ordinary user on a disposable runner or test container")
    installed = Path("/Library/PrivilegedHelperTools/org.freetunnel.helper" if MAC else "/opt/freetunnel-helper")
    assert not installed.exists(), "First connection requires a clean machine"
    assert all(info[4][0] in ("127.0.0.1", "::1") for info in socket.getaddrinfo("github.com", 443))
    # The production client binds endpoint sockets to the physical uplink.
    # This UDP connect selects its own source address without sending a packet.
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as uplink:
        uplink.connect(("192.0.2.1", 9))
        address = uplink.getsockname()[0]
    password = secrets.token_hex(24)
    key = secrets.token_bytes(32)
    direct = await interface()
    server = await asyncio.start_server(lambda r, w: serve_probe(r, w, key), "127.0.0.1", 0)
    async with server:
        with endpoint(server.sockets[0].getsockname()[1], "portable-endpoint.log", address, password) as cert:
            seed_profile(cert, address, password)
            first_addresses = await desktop_session(exe, key, direct)
            active = installed / "current"
            assert (active / "runtime").is_dir()
            stamp = active.lstat().st_mtime_ns
            print("PASS first desktop connection and authenticated TCP round trip", flush=True)
            next_addresses = await desktop_session(exe, key, direct)
            if first_addresses or next_addresses:
                assert first_addresses and next_addresses and first_addresses.isdisjoint(next_addresses), (
                    "New sessions must pick fresh private IPv6 addresses", first_addresses, next_addresses)
            assert active.lstat().st_mtime_ns == stamp, "Restarting FreeTunnel reinstalled the helper"
            print("PASS desktop restart and authenticated TCP round trip with the same helper", flush=True)


if __name__ == "__main__":
    asyncio.run(main(Path(sys.argv[1]).resolve(strict=True)))
