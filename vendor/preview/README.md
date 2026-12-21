# TrustTunnel compatibility preview

The workflow tests the client revision in `client-ref.txt`, the official endpoint
`v1.3.2-rc.1` binary with the stable 1.3.0 CLI, and post-RC endpoint commit
`908ff1a0f2aeee5e73c0437cf3e7abd16e886065`. The client revision is
`v1.3.2-rc.3`. Production builds use `scripts/upstream_ref.txt` and
`android/core-source.json`. The desktop backport for macOS DNS teardown
is already in RC.3. Both preview paths omit the stable dependency backport.
FreeTunnel 1.3.6 keeps the 1.3.0 client and takes only the RC.3 dependency set
for nghttp2 1.71.0, Brotli 1.2.1 and their matching NativeLibsCommon and DnsLibs
versions. Both builds use the same verified BoringSSL recipe from NativeLibsCommon 8.2.3.

To prepare a candidate from a local upstream clone containing that commit, run
`python3 scripts/prepare-core-preview.py desktop /path/to/TrustTunnelClient /tmp/tt-desktop`.
The destination must be new. Use `android` or `ios` for the corresponding
patch series. The overlay includes the migration error path, and Apple packet
counters around the upstream locking changes. The desktop adapter supports the stable
monitor constructor and serializes the candidate's monitor callbacks with
session updates on the Qt owner thread. The Linux job builds FreeTunnel
against the candidate and runs the core tests. It also checks the candidate's
HTTP/2 tunnel to the RC by fetching 16 short responses during a 6 MiB transfer
and verifying the received contents.

Two upstream early-ACK tests assume the IPv6 route is already known. Their
FreeTunnel fixtures use an empty domain list to exercise that contract. A
separate test uses two hostnames on the same IPv6 address with a working
direct uplink and an IPv4-only endpoint. IPv4 gets the existing 650 ms head
start. After SNI arrives only the excluded hostname may use the direct link.

## When the next client tag arrives

- Compare it to the preview commit before moving a production pin. Run the
  migration, IPv6 early ACK, split TLS record, QUIC handoff and DNS routing
  tests with the FreeTunnel patches. Check the Android and Apple SDK builds.
- The HTTP/2 defaults change from eight sessions of five connections to three
  sessions of eight. FreeTunnel inherits the defaults. Exercise concurrent
  short requests and a long transfer together before changing any pool size.
- FreeTunnel owns subscription consent, credential storage, refresh and local
  routing preferences. Any future switch to the upstream subscription fetch
  API must preserve those behaviours.
- Follow the upstream core checklist in [CONTRIBUTING.md](../../CONTRIBUTING.md),
  including recipe pins, notices, the public API and platform smoke tests.

## Endpoint upgrade

`v1.3.2-rc.1` exempts dedicated ping, speed-test, reverse-proxy and subscription
hosts from `rules.toml`. Before upgrading a server, review its dedicated hosts.
Move hosts requiring those rules to `main_hosts`, remove unused hosts or
restrict access at the network layer. Clients still need valid subscription
credentials. The RC supports `tls_profile` and `client_random_auth_key` in
subscription responses.

The post-RC endpoint includes the HTTP/2 flow-control crash fix, the h2
security update and an HTTP/3 end-of-response fix under packet loss. Confirm
all three in a tagged server release before recommending that version.
See the [endpoint changelog](https://github.com/TrustTunnel/TrustTunnel/blob/908ff1a0f2aeee5e73c0437cf3e7abd16e886065/CHANGELOG.md)
and [client changelog](https://github.com/TrustTunnel/TrustTunnelClient/blob/v1.3.2-rc.3/CHANGELOG.md).
