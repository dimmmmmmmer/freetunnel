# FreeTunnel user guide

Use this guide for installation details, settings and troubleshooting.
For downloads, supported systems and a quick overview, see the [README](README.md#download).
The desktop sections below cover Windows, macOS and Linux; phone and TV instructions
are in [Android and Android TV](#android-and-android-tv).

## Contents

- [Install and first launch](#install-and-first-launch)
- [Android and Android TV](#android-and-android-tv)
- [System tray and closing the window](#system-tray-and-closing-the-window)
- [Importing a configuration](#importing-a-configuration)
- [Split tunnelling](#split-tunnelling)
- [Kill switch](#kill-switch)
- [Settings](#settings)
- [Global hotkeys](#global-hotkeys)
- [External control](#external-control)
- [Updates](#updates)
- [Troubleshooting](#troubleshooting)

## Install and first launch

Desktop builds are **unsigned** (no code-signing certificates), so the OS may
warn on first launch.

### Windows

If SmartScreen warns: **More info** → **Run anyway**.

### macOS

Versions 1.2.5 and later require macOS 12 or newer. Version 1.2.4 requires macOS 14.4 or newer.

Right-click the app → **Open**. Or clear the quarantine flag:

```sh
xattr -dr com.apple.quarantine /Applications/FreeTunnel.app
```

### Linux

The .deb:

```sh
sudo apt install ./freetunnel-linux-x86_64.deb
```

The AppImage:

```sh
chmod +x freetunnel-x86_64.AppImage && ./freetunnel-x86_64.AppImage
```

### Administrator prompt

The VPN requires elevated privileges:

| Platform | What you see |
| --- | --- |
| Windows, installed | UAC during installation; connections use the installed helper service |
| Windows, portable or development build | A UAC prompt when the helper starts |
| macOS, Linux, signed releases | One administrator confirmation to install or authorize the helper for your account; subsequent connections and signed helper updates need no password |

The DMG and AppImage include the signed VPN helper. FreeTunnel installs it
locally on the first connection using administrator authorization. The Debian
package installs it during package setup. Subsequent connections reuse the
installed helper. The VPN stops when you **Quit** FreeTunnel.

To remove the installed helper, quit FreeTunnel first. On macOS:

```sh
sudo /Library/PrivilegedHelperTools/org.freetunnel.helper/current/runtime/FreeTunnel.app/Contents/MacOS/FreeTunnel --remove-helper
```

For an AppImage installation:

```sh
sudo /opt/freetunnel-helper/current/runtime/bin/FreeTunnel --remove-helper
```

Removing the Debian package removes its helper too. Removal revokes all accounts'
FreeTunnel helper grants; a later connection asks for administrator authorization
again. A failed or interrupted update keeps the last active runtime, and setup
can be retried on the next connection.

## Android and Android TV

### Installation and VPN permission

Install the APK using your browser or file manager. If Android blocks installation,
allow that app to install unknown apps, then open the APK again. The same APK works
on phones and TVs. On first connection, approve Android's VPN permission prompt.

### Sending configurations to a TV

1. Open **Configurations → Receive from phone** on the TV.
2. Keep your phone on the same local network and scan the QR code, or open the displayed address.
3. Paste one or more `tt://` links separated by spaces or new lines, or select configuration files.
4. Send them and review each configuration on the TV. **Add** is selected by default.

**Sent** means the item reached the TV; it still needs confirmation there.
Invalid items show an error. If only some items fail, retry those items rather
than sending the whole batch again. Keep the receive window open while sending.

### Routing and connection protection

Use the installed-app picker for app rules. Desktop drag-and-drop and hotkeys do
not apply on Android. Changing app rules may rebuild the Android VPN connection;
see [Android routing details](android/README.md#split-tunnelling).

For protection while the app is stopped or Android restarts it, enable Android's
**Always-on VPN** and **Block connections without VPN**, where the device offers
them. The in-app kill switch protects a running session; it does not replace
these system settings.

### Updating

Open **Settings → Maintenance → Check for updates**. Android may ask you to allow
FreeTunnel to install apps before the installer can open. After granting that
permission, return to FreeTunnel to continue the prepared update.

For platform-specific behavior and technical details, see the
[Android documentation](android/README.md).

### Connection statistics

On desktop, hover over the graph to see peak download and upload speeds for the
current connection. After disconnecting, the desktop and Android home screens
show the last session's duration and totals until the app process exits. Android
uses the system's counters for FreeTunnel, which include tunnel overhead and the
app's own network requests. An unavailable counter is shown as a dash.

## System tray and closing the window

The **system tray** (the menu bar on macOS) can connect or disconnect, switch
configs, show the window and quit.

| Platform | Title-bar close button |
| --- | --- |
| Windows | ✕ minimizes the window to the taskbar. Turn on **Minimize to tray** in Settings and ✕ hides it to the tray instead. Alt+F4 quits. |
| Linux | ✕ hides the window to the tray. If the tray is unavailable, ✕ minimizes the window. Both keep the VPN connected. The minimize button always asks the desktop to minimize the window. |
| macOS | The red button (or ⌘W) hides it. The menu-bar icon or the Dock brings it back. |

A window hidden to the tray comes back from the tray icon, or from **Show
FreeTunnel** in its menu. On Windows, ✕ quits if no system tray is available, even with
**Minimize to tray** enabled.

To quit, choose **Quit** in the tray menu (or press Ctrl+Q, or ⌘Q on macOS).

On Linux, **Quit** in the dock, Alt+F4 and a window manager's close command
also quit FreeTunnel and disconnect the VPN.

On Hyprland and sway, **Show FreeTunnel** (and the tray icon) brings a window that
is open but not in focus to the workspace you are on, and the window may blink once
as it does. To switch to the window's workspace instead, turn on Hyprland's
`misc:focus_on_activate`, or its `focus_on_activate` window rule for FreeTunnel
alone.

Force-killing the window, with Hyprland's `forcekillactive` or `killwindow`,
`hyprctl kill` or `xkill`, ends FreeTunnel, and the VPN with it. No program can
catch that.

## Importing a configuration

- **Configs → ＋**: create a new TOML, import from file, or paste a `tt://` link
  from the clipboard.
- **⌘V or Ctrl+V** on the **Configs** page pastes a `tt://` link the same way.
- **A `tt://` link** opened from a browser or another app imports too.

For a link, pasted or opened, FreeTunnel names the server the link would add and
asks before adding it. It asks the same way for the file a TrustTunnel endpoint
exports with `--format toml`, imported from file (see
[DEEP_LINK.md](DEEP_LINK.md#the-endpoints-toml-export)).

Passwords stay in the OS credential store: Keychain on macOS, Credential Manager
on Windows, libsecret on Linux.

### Subscriptions

Choose **Configs → ＋ → Subscription** and paste the HTTPS address supplied by
your provider. A subscription embedded in a link or TOML file offers the same
confirmation before downloading. Review the fetched server before adding it.
Subscription credentials are stored securely, outside exported configurations.

Open the server editor to **Refresh subscription** or **Stop updates**. Updates
preserve local routing, DNS and transport choices. A different server hostname
needs your confirmation. Automatic refresh is suspended when custom SNI is set;
use a manual refresh to decide when to contact the subscription server.
Desktop refreshes while running; Android checks for updates at least 24 hours old
while the app is open. Mobile background execution is subject to the operating
system, so use **Refresh subscription** when you need an update immediately.

### TLS profiles and QR export

The configuration editor on desktop and Android offers Chrome (the default),
Chrome Canary, Safari, Firefox, OkHttp, OpenSSL and BoringSSL. Each server keeps
its own choice. Old configurations using `default` map to BoringSSL.

On desktop, open a configuration's export menu and choose **Show QR code**.
In FreeTunnel for Android, choose **+ → Scan QR code**. The QR code includes the
connection credentials. A configuration too large for a QR code can be transferred
with **Export .toml…** instead.

## Split tunnelling

The **Split tunnelling** tab decides what goes through the tunnel. Rules are
manual addresses (a domain, an IP, a subnet) or programs, and both obey the **Mode**
switch at the top of the page:

| Mode | What is listed |
| --- | --- |
| *Bypass VPN* | goes around the tunnel |
| *Through VPN* | is the only thing inside it |

Use **Check route** beside the profile to check a domain, IPv4 or IPv6 address. For example, `192.0.2.7` matches `192.0.2.0/24`. Address checks include subnets and show the matching range for a geo list. The preview uses saved rules and cached geo lists locally, without a DNS lookup. It shows the matching manual rule, geo list or default. The profile you are editing may differ from the one assigned to your connection. Application, IP and server settings can change the actual route.

Each mode keeps its own domain/IP and application lists for every profile.
Switching modes restores that mode's saved lists. On upgrade, existing rules stay
in the mode you previously used; the other mode starts empty. Geo lists retain
their own explicit directions.

Under **Applications**, open **Choose…**, check several apps, then press **Apply**.
Selections survive searching for another app; **Cancel** or closing the popup
discards the draft. This works on desktop, phones and Android TV.

In *Through VPN* mode, unmatched traffic goes directly to its destination. If the
active profile has no usable VPN rule, FreeTunnel uses the tunnel as the default route.

### Geo lists

In the **Geo lists** block, open **Add list** and choose a ready-made list or
**Add your own list**, which opens a dialog.
Each list has its own **Through VPN / Bypass VPN** choice and can be turned off
without removing it. Lists belong to the selected split profile. A new installation
starts with **Russian sites** and **Russian IP addresses**, both enabled with
**Bypass VPN**. Existing profiles and lists you remove are kept as you left them.

Custom sources use an HTTPS download address. Choose **Sites** for domains or
**IP addresses** for subnets. Plain text lists contain one entry per line;
V2Ray-format `.dat` files also need a category after `#`, for example
`https://example.org/geosite.dat#youtube`. Regular expressions and keyword
matches are skipped; the card reports how many entries were skipped.

Manual destination rules win over geo lists. If two geo lists disagree,
**Through VPN** wins. Domain rules require a hostname visible to the core
(for example through DNS or TLS); a connection whose hostname cannot be
identified is matched by its IP address.

Use **Update** to refresh a list, or choose automatic updates every 1, 2, 5 or
24 hours. Choose **Never** for manual updates only after the initial download. Updates run
while FreeTunnel is running; opening the app checks for overdue lists. Failed
downloads keep the last valid copy. The list card shows its last update and
any error. A list that has never loaded cannot route traffic yet.

Android and Android TV use the same lists and priorities. Updating active
routing rules there may briefly reconnect the VPN. In **Through VPN** mode,
selected applications use VPN; other applications follow the destination rules.
If the operating system cannot identify an application's connection, that
connection is blocked instead of being sent through an arbitrary route.
Very large combined lists fall back to the full tunnel with a notice.

DNS follows the core's domain-routing policy. A domain routed through VPN uses
the configured VPN DNS; a bypassed domain uses system DNS directly. An application
rule does not necessarily cover queries made by a shared OS resolver on that
application's behalf. In selective mode, add the required domain to **Through
VPN** as well when its DNS must use the tunnel. See the
[DNS investigation](docs/dns-routing.md) for the tested behavior and limits.

On Linux, incoming TCP connections and UDP sockets bound to a local IP keep
their direct reply path, including services on nonstandard ports. Linux requires `iproute2`
and `nftables` (installed automatically by the Debian package). The counter on
`tun0` includes intercepted traffic that the core subsequently sends directly;
it does not measure only traffic to the VPN server.

### Incoming services while connected

Windows and macOS preserve the direct reply path for TCP connections and UDP
sockets bound to the service's local IP. On Windows, the kill switch also
controls whether an incoming connection is allowed: see
[ports a config opens](#windows-ports-a-config-opens).

Android preserved the incoming TCP reply path in the API 35 and Android TV
API 34 emulator probes with an authenticated VPN connection.
An application's incoming UDP
replies can instead enter the VPN, even when its UDP socket is bound to a local
IP. To keep a UDP server reachable from clients whose addresses are routed
through the VPN, add its application to **Applications** in **Bypass VPN** mode
in the active config's split profile. This excludes that application's outgoing
connections too; other applications keep their existing routing rules. Clients
already covered by **Excluded routes**, including the default private LAN
ranges, do not need this application exception. If the server application's
new outgoing connections must stay in the VPN, application bypass does not
meet that requirement: a transparent incoming-UDP exception is not currently
supported on Android.

A UDP server listening on every address (`0.0.0.0` or `::`) must choose the
correct source address for its replies on a computer with multiple interfaces.
Otherwise the operating system can choose the VPN address. This also applies
to Linux with the reply-routing fix. Set the server's listening address to
the appropriate local IP, or use a server that preserves the destination
address of each request when replying. On Android, binding to a local IP alone
does not replace the application exception described above.

These are reply-routing checks, not a guarantee of reachability through an
upstream firewall or carrier NAT. The tested environments and remaining gaps
are listed in [the incoming routing probe notes](tests/INCOMING_ROUTING.md).

### Changes while connected

On desktop, every change on this page, turning split tunnelling on or off included, reaches
a tunnel that is already up without reconnecting it:

- A program rule applies from the program's next connection.
- After a change to the addresses or the mode, connections that were open start
  again under the new rules.

### Program rules

Add a program in any of three ways:

- pick it from the list of what is installed;
- drag its icon onto the page;
- pick the file yourself.

What to expect:

- Nothing extra is installed for this: no driver, no system extension, no
  permission dialog.
- A rule added while the VPN is up applies to the next connection rather than
  the next session. Which program a connection belongs to is worked out by
  asking the operating system who owns the socket.
- On Windows, a rule for an app that updates itself the way Discord and Slack
  do, from a folder named after each version, names the app and keeps matching
  it after its updates.

### Profiles

Rules are grouped into profiles, addresses and programs both, and a config can
be tied to one. A set for work and a set for everything else can then be
switched between without retyping either.

Switching to another config while connected reconnects, with the new config's
profile.

On desktop and Android, open **Actions** next to **Profile** to duplicate,
export or import a profile. A copy becomes the profile you are editing. Existing
connections keep their assignments. Select the new profile in the config editor
when you want to use it.

The JSON file contains both modes, their application rules and geo list settings.
Server configs and passwords stay on the device. Check geo list URLs for private
tokens before sharing. Only import profiles you trust, as enabled lists contact
their sources. Apps are skipped when moving between different operating systems.

### Excluded routes

**Settings → Excluded routes** lists subnets that stay outside the tunnel for
every config.

- They are added to the routes a config excludes itself, not used in their
  place. A config made in FreeTunnel or imported from a link already keeps
  local networks and multicast outside the tunnel, and emptying the list in
  Settings does not change that.
- Unlike the rules above, a change to this list while connected reconnects.
- A route of every address (`0.0.0.0/0`, `::/0`) is refused here and on the
  Split tunnelling page, since it would take all of that traffic out of the
  tunnel.

## Kill switch

Turn it on in **Settings → Security**. It is for a connection that is not up:
while FreeTunnel connects, or brings back a connection that dropped, connections
that would have gone out over the open network are refused instead. What split
tunnelling sends around the tunnel still goes.

A first connect that keeps failing keeps trying, blocked, until it gets through
or you press **Disconnect**. The status reads "Connecting…" ("Waiting for
network…" while there is none), and the window says why it is failing.

### When it applies

The block belongs to the running VPN session, so it is not a firewall of its
own:

| Situation | The block |
| --- | --- |
| FreeTunnel is connecting, or bringing back a connection that dropped | On |
| You change anything on the **Split tunnelling** page | Stays on: the session stays up, and the block with it ([how changes apply](#changes-while-connected)) |
| While connected, you switch configs, or change the excluded routes, the kill switch itself or, on Windows, **Let the VPN config open ports** | Lifts for the moment it takes to build a session anew |
| The server refuses the login or its certificate, and FreeTunnel starts over | Lifts for a moment, as above |
| The config names its server by a domain name rather than an IP address, and that name cannot be looked up | None: there is no session at all |
| The VPN is off, or an error has stopped it | None: nothing is blocked |

### Windows: ports a config opens

FreeTunnel ignores the ports a config file names to pass the kill switch
(`killswitch_allow_ports`) unless **Let the VPN config open ports** is on. That
setting is under the kill switch in Settings.

- Use it, for example, to reach this computer over Remote Desktop while the kill
  switch is on.
- It is one setting for every config, including any you import later, so turn
  it on only if you trust every config you use.

## Settings

| Section | What is there |
| --- | --- |
| **General** | Language (English, Русский), Theme (System, Light, Dark), Launch at system startup, Connect on startup, [VPN by network](#vpn-by-network); on Windows, Minimize to tray |
| **Security** | [DNS and call settings](#dns-and-call-settings), [Kill switch](#kill-switch), on Windows, [Let the VPN config open ports](#windows-ports-a-config-opens) |
| **Excluded routes** | Subnets that stay outside the tunnel for every config ([details](#excluded-routes)) |
| **Hotkeys** | Enable, then Toggle VPN, Connect and Disconnect ([details](#global-hotkeys)) |
| **Logging** | Enable logging (app events and forwarded core messages appear together); Verbose logs (full VPN core detail, for debugging) |
| **Maintenance** | Check for updates ([details](#updates)), and the version you run |

### VPN by network

Open **Settings → VPN by network**, turn on **Manage VPN automatically** and choose a mode. **Bypass VPN** disconnects on selected networks and connects on the rest. **Through VPN** connects only on selected networks. Each mode remembers its own selection. With an empty list, Bypass VPN connects everywhere and Through VPN disconnects everywhere.

Choose all Wi-Fi, Ethernet or mobile data, or type individual Wi-Fi names and press Enter. **Save** also adds the last name you typed. Selecting all Wi-Fi keeps individual names for later. Names match the whole SSID, including case and spaces. When you type a new name, `*` matches any number of characters and `?` matches one. For example, `Name-*` covers both `Name-East` and `Name-West`. Names already saved and names added with **Add current network** stay literal. Different access points can share a name. Use specific patterns to avoid bypassing VPN on unrelated networks.

Each mode has its own Wi-Fi timer. **VPN disconnection delay on Wi-Fi** in Bypass VPN keeps the tunnel up for 10 seconds by default. **VPN connection delay on Wi-Fi** in Through VPN defaults to **Immediately**. If you choose a delay, traffic can go outside the tunnel until VPN connects. Options are immediate, 5, 10 or 30 seconds, or 1 or 5 minutes. FreeTunnel checks the network again when the timer expires. Manual actions, Ethernet and mobile data skip the timer.

On macOS and Windows you may need location access, and Linux reads names through NetworkManager. If a name is unavailable, the network follows the rule for unlisted Wi-Fi.

Save applies the rules to the selected configuration. The app must be running, including in the tray. Rules take priority over Connect on startup. A manual change lasts until the physical network changes, including across a brief interruption on a recognized Wi-Fi network. Select **Return to automatic mode** on Home to end the pause early. Home shows the seconds left before a delayed connection or disconnection. Turning off automatic management leaves the current connection as it is.

### DNS and call settings

Both switches under **Settings → Security** are off by default. You can change them while connected.

- **DNS always through VPN** sends DNS lookups handled by FreeTunnel to the VPN resolver, including lookups for bypassed sites. New connections on TCP or UDP port 853 (DNS over TLS or QUIC) also use the VPN, keeping the resolver chosen by the app. Explicit app rules take priority for these connections. DNS over HTTPS follows the same rules as other HTTPS traffic. The setting applies only to traffic that reaches FreeTunnel.
- **Look up my IP through VPN for calls** sends new UDP address-discovery requests (STUN) over the VPN. During endpoint recovery these requests can fail until the tunnel returns. Apps explicitly set to bypass keep their route. Audio and video follow your usual split-tunnelling rules. Fully disconnecting FreeTunnel ends this protection.

## Global hotkeys

Set hotkeys for toggle, connect and disconnect in **Settings → Hotkeys**. They
are off until you turn them on there.

- A hotkey needs Ctrl, Alt or Meta (⌘, ⌥ or ⌃ on macOS), unless it is one of
  F1–F12.
- Hotkeys work while the window is minimized or hidden.
- On Linux they need an X11 (Xorg) session: under Wayland the setting is
  unavailable.

## External control

Three commands control the VPN from outside the window:

- `freetunnel://toggle`
- `freetunnel://connect`
- `freetunnel://disconnect`

`tt://…` links import a config; see
[Importing a configuration](#importing-a-configuration).

### From a Stream Deck button or a script

Run FreeTunnel with the command as its argument. A running FreeTunnel acts on
it at once and leaves the window alone, as with the hotkeys; otherwise
FreeTunnel starts and acts on it.

Windows (or wherever you installed it):

```bat
"C:\Program Files\FreeTunnel\FreeTunnel.exe" freetunnel://toggle
```

macOS:

```sh
/Applications/FreeTunnel.app/Contents/MacOS/FreeTunnel freetunnel://toggle
```

Linux, .deb:

```sh
freetunnel freetunnel://toggle
```

Linux, AppImage: the AppImage's path followed by the command.

```sh
/path/to/freetunnel-x86_64.AppImage freetunnel://toggle
```

### Opened as a link

The same URL works opened as a link too: from a browser, a document, `open` on
macOS or `xdg-open`. But any web page can open a link, so:

- a link that would turn the VPN off brings up the window and asks first;
- connecting is not asked about.

See [DEEP_LINK.md](DEEP_LINK.md#freetunnel-control-links-separate).

### One FreeTunnel per user

Each user runs one FreeTunnel. Launching it again, with a command or without,
hands over to the copy already running.

If that copy cannot be reached, as when the keyring that holds its launch key is
locked, the new launch closes without acting on the command rather than start a
second FreeTunnel. Run it again once the keyring is unlocked.

## Updates

FreeTunnel looks for a newer release shortly after it starts, and
**Settings → Maintenance → Check for updates** looks again.

Updates are verified with SHA-256 manifests and Ed25519 signatures before
install. How, and what that guards against: [SECURITY.md](SECURITY.md).

## Troubleshooting

- **A desktop window is blank or menus disappear:** close FreeTunnel completely
  (including its tray icon), then try software rendering in a new terminal. In
  PowerShell: `$env:QT_QUICK_BACKEND="software"; & "C:\path\to\freetunnel.exe"`;
  on Linux: `QT_QUICK_BACKEND=software freetunnel`; on macOS:
  `QT_QUICK_BACKEND=software /Applications/FreeTunnel.app/Contents/MacOS/freetunnel`.
  Use your installed executable path; close that terminal after testing.
  Hardware acceleration remains the default; this workaround only changes
  how the window is drawn.
- **The TV cannot receive a configuration:** keep the receive window open and check
  that both devices are on the same local network. Guest Wi-Fi or client isolation
  can prevent the phone from reaching the TV.
- **A configuration is rejected:** copy the complete `tt://` link or obtain the
  original TOML file from your provider. Check the error shown for that item.
- **The VPN cannot connect:** check the device's date and time, network access and
  the server details supplied by your provider. Use **Logs** to see the reported error.
- **An update cannot be verified:** download it again using the official release
  link in the README. Do not bypass verification.

When reporting a problem, include the app version, device/OS, steps to reproduce
and the relevant error. Remove passwords, authentication keys and private server
addresses before sharing logs or screenshots.

Report ordinary bugs in [Issues](https://github.com/dimmmmmmmer/freetunnel/issues).
For private vulnerability reports, use [SECURITY.md](SECURITY.md).
Build instructions belong in [CONTRIBUTING.md](CONTRIBUTING.md); dependency licenses
and source information are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
