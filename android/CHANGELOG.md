# Android changes

## Unreleased

- Find installed apps without launcher icons, including Android Auto, by name or package on phones and TVs.
- Show a countdown for scheduled Wi-Fi changes and the selected mode in Settings.
- Check the expected route for a domain or IP address locally in the selected split profile and see which rule determined it.

- Renamed Auto-connect to **VPN by network** to cover both automatic connection and disconnection.
- Set independent Wi-Fi delays for automatic connection in Through VPN and disconnection in Bypass VPN. Connection is immediate by default. Existing disconnection settings are preserved.
- Add a Wi-Fi name with Enter or Save in the simplified network rules dialog.
- Keep manual pauses on recognized Wi-Fi across reconnects and restarts, resume from the notification, and open Location settings when Android hides Wi-Fi names.

## 1.3.5

### Highlights

- **Choose when FreeTunnel connects automatically.** In Settings → Auto-connect, choose Bypass VPN to skip selected networks or Through VPN to connect only on those networks. Each mode remembers its own list. Auto-connect is off by default.
- **Match Wi-Fi names with patterns like `Office-*`.** A manual choice lasts until the network changes. Before disconnecting automatically on Wi-Fi, FreeTunnel waits 10 seconds by default. You can change the delay or turn it off.
- **Duplicate, export or import split-tunnel profiles.** Open Actions next to Profile. Both modes and geo lists transfer together. App rules transfer only between Android devices.
- **See your last session on Home.** After disconnecting, you can see the session duration and traffic totals.

### Changed

- **Home explains when a network rule or a manual pause keeps VPN off.** On public Wi-Fi, FreeTunnel waits for sign-in before connecting automatically.
- **FreeTunnel reuses geo rules and groups list updates when connecting.** Thanks to [FreeTunnel X](https://github.com/bkaganovich-stack/freetunnel-x) for the geo list and auto-connect improvements.

### Fixed

- **Apps can try IPv4 sooner when the selected route cannot reach an IPv6 address over TCP.**

## 1.3.4

### Fixed

- **DNS always through VPN now covers encrypted DNS on port 853.** New DNS over TLS and DNS over QUIC connections follow this setting. Explicit app rules still take priority.
- **Server authentication keys are preserved when you update a subscription or share its configuration by QR code.**

## 1.3.3

### Highlights

- **Share a configuration by QR code.** Open its export menu and scan the code with FreeTunnel on another Android device.
- **See the last minute of download and upload speeds on Home.**
- **Route DNS and WebRTC public IP discovery through the VPN independently.** Both switches are under Settings → Security and start off. Apps explicitly set to Bypass VPN keep their route for calls.

### Fixed

- **VPN bypass can use another network for IPv6** when the default network has no route to the destination. A new tunnel also picks private addresses outside the subnets already in use.
- **Subscriptions can update from a server with its own certificate.** FreeTunnel uses the certificate pinned in the link or configuration and connects to the configured server address. Subscription URLs follow the same rules as on desktop, including relative redirects from a URL with no path.

## 1.3.0

- **Updated to stable TrustTunnel 1.3.0.** Choose a TLS profile for each server in the configuration editor; imported authentication keys and TLS choices remain intact.
- **Bypass VPN and Through VPN keep separate saved lists** of domains, IPs and applications in every split profile.
- **Select several apps in one popup on phones and TVs.** Apply saves the selection together; Cancel leaves the rules unchanged.
- **Single-label wildcard rules such as `*.ru` and `*.su` are accepted.**
- **New installations start with Russian sites and Russian IP addresses bypassing VPN.** Custom geo lists are added in a dialog.
- **Known hostnames remain visible in geo-routing logs**, including IPv6 connections.
- **VPN recovery preserves bypassed DNS and direct connections.** Shared-address routing and malformed native configurations are handled correctly.
- **Background geo refresh preserves saved routing choices**, including whether split tunnelling is enabled.
- **Releases contain one APK**, with the version in its filename.

## 1.2.5

- Added geo lists, subscriptions and easier bulk configuration imports.
- Fixed routing when selected apps and destinations are used together, so unselected traffic stays outside the VPN.
- Improved phone and TV controls, routing settings and readable, exportable logs.
- The connection logo turns green when connected; new installations start in dark mode.
- Updated the VPN core to stable TrustTunnel 1.1.12 and refreshed dependencies.

## 1.2.4

- FreeTunnel for Android phones, tablets and TVs: import your configuration and connect.
- Send multiple links or files from your phone to the TV, with clear delivery and error messages.
- Improved remote navigation, the TV launcher icon and Russian labels.
- Fixed saving split-tunnelling settings. Updated the VPN core to stable TrustTunnel 1.1.11.

Requires Android 8.0 or newer. The same APK works on phones and Android TV.
