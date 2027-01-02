# TrustTunnel compatibility preview

The preview pins [TrustTunnelClient after 1.3.2-rc.5](https://github.com/TrustTunnel/TrustTunnelClient/commit/35c8a4613ea4f2d31b21caa20e50cf1e8f89caf4)
in `client-ref.txt`. It tests the official endpoint `v1.3.2-rc.1` binary with
the stable 1.3.0 CLI and checks subscriptions against
[the post-RC endpoint](https://github.com/TrustTunnel/TrustTunnel/commit/fadeef9653575f9ca2127c76524a68e0ab782c96).

Production builds keep the 1.3.0 client in `scripts/upstream_ref.txt` and
`android/core-source.json`, with the RC.3 dependency backports and the
[upstream TLS socket fix](https://github.com/TrustTunnel/TrustTunnelClient/commit/c3a91bd9844c5d955e4eb2c212f07dc0c9968905).
Both preview paths skip the stable patches listed in `already-upstream.txt`.
The preview overlay pins the NativeLibsCommon 8.2.7 recipe and digest.
The stable recipe stays at 8.2.3. Linux CI runs the same TLS socket tests
for both clients.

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
security update and fixes for HTTP/3 downloads and UDP forwarding. Confirm
these changes in a tagged server release before recommending that version.
See the [endpoint changelog](https://github.com/TrustTunnel/TrustTunnel/blob/fadeef9653575f9ca2127c76524a68e0ab782c96/CHANGELOG.md)
and [client changelog](https://github.com/TrustTunnel/TrustTunnelClient/blob/35c8a4613ea4f2d31b21caa20e50cf1e8f89caf4/CHANGELOG.md).

## macOS system extension assessment

Keep the bundled helper for the current desktop installer. The [upstream
CLI](https://github.com/TrustTunnel/TrustTunnelClient/tree/35c8a4613ea4f2d31b21caa20e50cf1e8f89caf4/trusttunnel#macos-system-extension-macos-only)
can instead hand the tunnel to an Apple packet tunnel provider. Its separate
[host and extension](https://github.com/TrustTunnel/TrustTunnelClient/tree/35c8a4613ea4f2d31b21caa20e50cf1e8f89caf4/platform/macos-sysext-app)
target macOS 12. The CLI installs the host under `/Applications` and asks for
system approval. A user without write access there can still need an
administrator. Switching backends cannot promise a prompt-free first launch.

The [desktop build](../../.github/workflows/build.yml) uses ad hoc signing.
For distribution outside the App Store we would need our own app and extension
identifiers, an app group, team provisioning profiles, Developer ID signing
and [notarization](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution).
The host needs the system-extension installation entitlement. Both targets
need the [Network Extensions entitlement](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.developer.networking.networkextension)
with `packet-tunnel-provider-systemextension` for Developer ID distribution.
The upstream packaging script uses AdGuard's team and profiles by default.

Before a switch, test an opt-in build on a signed Mac installation.

1. Pass credentials through a scoped Keychain reference. The CLI gives its
   host a bookmark to the configuration directory. Avoid granting access to
   the whole FreeTunnel profile directory.
2. Check approval, refusal, upgrade, restart and removal. Stop the old tunnel
   before activating the new one. On failure keep traffic blocked when the
   kill switch requires it and offer an explicit return to the helper.
3. Verify per-app and domain routing, live rule edits, server switches, IPv6
   with Wi-Fi and Ethernet, DNS restoration, sleep and reconnect, and session
   statistics. The CLI requires a stopped tunnel for `start`, so verify how
   live changes reach the provider before replacing the current control path.

The macOS preview runs the upstream `test_sysext` controller suite using
temporary host bundles. Its live connection check still uses the FreeTunnel
desktop path. Neither test signs or activates a system extension.
