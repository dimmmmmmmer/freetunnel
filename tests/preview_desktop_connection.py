"""Connect through the real FreeTunnel helper on a disposable CI runner."""
import asyncio
import hashlib
import hmac
import json
import os
from pathlib import Path
import secrets
import socket
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).parent / "installed-helper"))
from portable_vpn import (
    DEST, MAC, TUN_DNS, connection_config, endpoint, initial_macos_dns, interface, serve_probe, wait_for_macos_dns,
)


async def helper_connection(exe, token_file, port):
    argv = [str(exe), "--helper", "--port", str(port), "--token-file", str(token_file)]
    if os.name != "nt":
        argv = ["sudo", "-n", *argv]
    proc = await asyncio.create_subprocess_exec(*argv)
    try:
        async with asyncio.timeout(25):
            while proc.returncode is None:
                try:
                    reader, writer = await asyncio.open_connection("127.0.0.1", port)
                    return proc, reader, writer
                except OSError:
                    await asyncio.sleep(.2)
            raise RuntimeError(f"Helper exited with {proc.returncode}")
    except BaseException:
        if proc.returncode is None:
            proc.terminate()
            await proc.wait()
        raise


def send(writer, **message):
    writer.write(json.dumps(message).encode() + b"\n")


async def event(reader, kind, state=None):
    async with asyncio.timeout(90):
        while line := await reader.readline():
            message = json.loads(line)
            if message["ev"] == "error":
                raise RuntimeError(message["msg"])
            if message["ev"] == "state":
                print("Helper:", message["state"], flush=True)
            if message["ev"] == kind and (state is None or message.get("state") == state):
                return message
    raise RuntimeError("Helper closed the connection")


async def selected_interface():
    if os.name != "nt":
        return await interface()
    # Find-NetRoute also returns the selected source address. Report the winning
    # adapter from the route record, just like macOS route get and Linux ip route get.
    cmd = (f"(Find-NetRoute -RemoteIPAddress {DEST[0]} | "
           "Where-Object { $_.CimClass.CimClassName -eq 'MSFT_NetRoute' }).InterfaceIndex")
    query = await asyncio.create_subprocess_exec("powershell.exe", "-NoProfile", "-NonInteractive",
                                                 "-Command", cmd, stdout=asyncio.subprocess.PIPE)
    output, _ = await query.communicate()
    if query.returncode or not output.strip().isdigit():
        raise RuntimeError(f"Cannot determine the Windows test route: {output!r}")
    return output.strip().decode("ascii")


async def verify_payload(key):
    # No proxy. This address exists only behind the endpoint's test forwarder.
    async with asyncio.timeout(20):
        stream, peer = await asyncio.open_connection(*DEST)
        try:
            challenge = secrets.token_bytes(32)
            peer.write(challenge)
            await peer.drain()
            if not hmac.compare_digest(await stream.readexactly(32), hmac.digest(key, challenge, "sha256")):
                raise RuntimeError("Incorrect tunnel response")
        finally:
            peer.close()
            await peer.wait_closed()


async def run_session(exe, token_file, config, key):
    direct = await selected_interface()
    if MAC:
        original_dns = await initial_macos_dns()
    token = token_file.read_text().encode()
    with socket.socket() as reserve:
        reserve.bind(("127.0.0.1", 0))
        port = reserve.getsockname()[1]
    proc, reader, writer = await helper_connection(exe, token_file, port)
    try:
        nonce = secrets.token_hex(16)
        send(writer, cmd="hello", nonce=nonce)
        challenge = await event(reader, "challenge")
        proof = hmac.new(token, ("helper:" + nonce).encode(), hashlib.sha256).hexdigest()
        if not hmac.compare_digest(challenge["proof"], proof):
            raise RuntimeError("Invalid helper proof")
        send(writer, cmd="auth", proof=hmac.new(token, ("gui:" + challenge["nonce"]).encode(), hashlib.sha256).hexdigest())
        await event(reader, "ready")
        send(writer, cmd="connect", configToml=config, requestId="1", stagedRouting=True, domains=[], selective=False, rules=[], loggingEnabled=False)
        await event(reader, "state", "Connected")
        # Issue a real request at the same instant a GUI would announce Connected.
        # Independently confirm the winning route and a second application request.
        async with asyncio.TaskGroup() as requests:
            requests.create_task(verify_payload(key))
            async with asyncio.timeout(30):
                while (tunnel := await selected_interface()) == direct:
                    await asyncio.sleep(.25)
            print(f"Test route {DEST[0]} moved from {direct} to {tunnel}", flush=True)
            await verify_payload(key)
        print("PASS first TCP request immediately after Connected and second request on the selected route", flush=True)
        if MAC:
            await wait_for_macos_dns(TUN_DNS)
        send(writer, cmd="disconnect")
        await event(reader, "state", "Disconnected")
        async with asyncio.timeout(30):
            while await selected_interface() != direct:
                await asyncio.sleep(.25)
        if MAC:
            await wait_for_macos_dns(original_dns)
            print("PASS macOS restored the pre-VPN default DNS servers", flush=True)
    finally:
        writer.close()
        await writer.wait_closed()
        await asyncio.wait_for(proc.wait(), 20)
    if proc.returncode:
        raise RuntimeError(f"Helper exited with {proc.returncode}")
    print("PASS authenticated TCP round trip through the native TUN and clean disconnect", flush=True)


async def main():
    if os.environ.get("RUNNER_ENVIRONMENT") != "github-hosted":
        raise SystemExit("Run on a disposable GitHub-hosted runner")
    exe = Path(sys.argv[1]).resolve(strict=True)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as uplink:
        uplink.connect(("192.0.2.1", 9))
        address = uplink.getsockname()[0]
    key = secrets.token_bytes(32)
    password = secrets.token_hex(24)
    server = await asyncio.start_server(lambda r, w: serve_probe(r, w, key), "127.0.0.1", 0)
    async with server:
        with tempfile.TemporaryDirectory() as work:
            token = Path(work) / ".fthelper-preview"
            token.touch(mode=0o600)
            token.write_text(secrets.token_hex(16))
            with endpoint(server.sockets[0].getsockname()[1], "preview-endpoint.log", address, password) as cert:
                try:
                    config = connection_config(cert, address, password)
                    await run_session(exe, token, config, key)
                    if MAC:
                        await run_session(exe, token, config, key)
                except Exception:
                    evidence = [line for line in Path("preview-endpoint.log").read_text(errors="replace").splitlines()
                                if DEST[0] in line and "password" not in line.lower()]
                    print("Endpoint records for test destination:", *evidence[-8:], sep="\n", flush=True)
                    raise


if __name__ == "__main__":
    asyncio.run(main())
