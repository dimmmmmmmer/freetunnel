import QtQuick
import QtQuick.Layouts
import "../components"
import ".."

Item {
    id: settingsRoot
    required property var shell
    required property var backend
    required property var theme

    TapHandler { onTapped: settingsRoot.forceActiveFocus() }
    Flickable {
        anchors.fill: parent
        contentWidth: width // pin content to the viewport so margins stay symmetric
        contentHeight: setcol.height; clip: true
        interactive: contentHeight > height
        ColumnLayout {
            id: setcol; anchors.left: parent.left; anchors.right: parent.right
            anchors.leftMargin: 18; anchors.rightMargin: 18; spacing: 0
            Item { Layout.preferredHeight: 6 }
            SectionLabel { text: qsTr("General"); theme: settingsRoot.theme }
            Dropdown { label: qsTr("Language"); value: backend.language; shell: settingsRoot.shell; theme: settingsRoot.theme
                model: [{v:"en",t:"English"},{v:"ru",t:"Русский"}]
                onPicked: function(v){ backend.language = v } }
            Sep { theme: settingsRoot.theme }
            Dropdown { label: qsTr("Theme"); value: backend.themeMode; shell: settingsRoot.shell; theme: settingsRoot.theme
                model: [{v:"system",t:qsTr("System")},{v:"light",t:qsTr("Light")},{v:"dark",t:qsTr("Dark")}]
                onPicked: function(v){ backend.themeMode = v } }
            Sep { theme: settingsRoot.theme }
            RowLayout { Layout.fillWidth: true; Layout.preferredHeight: 42
                Text { Layout.fillWidth: true; Layout.minimumWidth: 0; elide: Text.ElideRight
                       text: qsTr("Launch at system startup"); color: theme.text; font.pixelSize: 14 }
                Toggle { accent: theme.accent; offColor: theme.toggleOff; checked: backend.autoStart; onToggled: function(v){ backend.autoStart = v } } }
            Sep { theme: settingsRoot.theme }
            RowLayout { Layout.fillWidth: true; Layout.preferredHeight: 42
                Text { Layout.fillWidth: true; Layout.minimumWidth: 0; elide: Text.ElideRight
                       text: qsTr("Connect on startup"); color: theme.text; font.pixelSize: 14 }
                Toggle { accent: theme.accent; offColor: theme.toggleOff; enabled: !backend.networkRules.active
                         checked: enabled && backend.autoConnect; onToggled: function(v){ backend.autoConnect = v } } }
            Sep { theme: settingsRoot.theme }
            RowLayout { Layout.fillWidth: true; Layout.preferredHeight: 42
                Text { Layout.fillWidth: true; Layout.minimumWidth: 0; elide: Text.ElideRight
                       text: qsTr("VPN by network"); color: theme.text; font.pixelSize: 14 }
                Text {
                    objectName: "networkSettings"
                    text: !backend.networkRules.active ? qsTr("Set up")
                          : backend.networkRules.through ? qsTr("Through VPN") : qsTr("Bypass VPN")
                    color: networkMouse.containsMouse || activeFocus ? theme.text : theme.accent
                    font.pixelSize: 14; activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("VPN by network")
                    Accessible.onPressAction: settingsRoot.shell.overlay = "networks"
                    Keys.onReturnPressed: settingsRoot.shell.overlay = "networks"
                    Keys.onSpacePressed: settingsRoot.shell.overlay = "networks"
                    MouseArea { id: networkMouse; anchors.fill: parent; anchors.margins: -6; hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor; onClicked: settingsRoot.shell.overlay = "networks" }
                }
            }
            Sep { objectName: "minimizeToTraySep"; theme: settingsRoot.theme
                  visible: Qt.platform.os === "windows" }
            // The ✕ hides the window to the tray instead of minimising it to the
            // taskbar. Windows alone: Linux already hides to the tray on close, and
            // macOS hides from its own red button, so the switch would do nothing
            // there and is not shown.
            RowLayout { objectName: "minimizeToTrayRow"
                Layout.fillWidth: true; Layout.preferredHeight: 42
                visible: Qt.platform.os === "windows"
                ColumnLayout {
                    Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight
                           text: qsTr("Minimize to tray"); color: theme.text; font.pixelSize: 14 }
                    Text { Layout.fillWidth: true; elide: Text.ElideRight
                           text: qsTr("the close button hides the window to the tray")
                           color: theme.textFaint; font.pixelSize: 12 }
                }
                Toggle { objectName: "minimizeToTrayToggle"; accent: theme.accent; offColor: theme.toggleOff
                         checked: backend.minimizeToTray
                         onToggled: function(v){ backend.minimizeToTray = v } } }
            Item { Layout.preferredHeight: 16 }
            SectionLabel { text: qsTr("Security"); theme: settingsRoot.theme }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: credWarnCol.implicitHeight + 20
                radius: 8
                visible: backend.credentialStorageWarning.length > 0
                color: Qt.rgba(1, 0.75, 0.2, theme.dark ? 0.12 : 0.18)
                border.color: Qt.rgba(1, 0.75, 0.2, 0.45)
                border.width: 1
                ColumnLayout {
                    id: credWarnCol
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 4
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: backend.credentialStorageWarning
                        color: theme.text
                        font.pixelSize: 13
                    }
                }
            }
            Item {
                Layout.preferredHeight: 8
                visible: backend.credentialStorageWarning.length > 0
            }
            RowLayout { Layout.fillWidth: true; Layout.preferredHeight: 42
                ColumnLayout {
                    Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight
                           text: qsTr("Kill switch"); color: theme.text; font.pixelSize: 14 }
                    // What it covers, not more. The block lives in the VPN core's
                    // session, so it holds while a dropped connection is recovered
                    // and is gone while the VPN is off or a session is being built
                    // anew (a config switch, an excluded-route edit). "Outside the
                    // VPN" promised all of that; the README says the rest.
                    Text { Layout.fillWidth: true; elide: Text.ElideRight
                           text: qsTr("block traffic if the VPN drops"); color: theme.textFaint; font.pixelSize: 12 }
                }
                Toggle { accent: theme.accent; offColor: theme.toggleOff; checked: backend.killSwitch; onToggled: function(v){ backend.killSwitch = v } } }
            // Hands the kill switch's exceptions back to the VPN config: the ports
            // its killswitch_allow_ports names, which the helper drops while this is
            // off. Only the Windows core has such exceptions, so elsewhere the
            // switch would do nothing and is not shown. Dimmed with the kill switch,
            // as without it nothing is blocked.
            RowLayout { objectName: "killSwitchPortsRow"
                Layout.fillWidth: true; Layout.preferredHeight: Math.max(42, implicitHeight + 8)
                visible: Qt.platform.os === "windows"
                enabled: backend.killSwitch
                opacity: backend.killSwitch ? 1 : 0.45
                ColumnLayout {
                    Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight
                           text: qsTr("Let the VPN config open ports"); color: theme.text; font.pixelSize: 14 }
                    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap
                           text: qsTr("the config decides which ports bypass the kill switch")
                           color: theme.textFaint; font.pixelSize: 12 }
                }
                Toggle { objectName: "killSwitchPortsToggle"; accent: theme.accent; offColor: theme.toggleOff
                         checked: backend.killSwitchPortsFromConfig
                         onToggled: function(v){ backend.killSwitchPortsFromConfig = v } } }
            RowLayout {
                Layout.fillWidth: true; Layout.preferredHeight: Math.max(42, implicitHeight + 8)
                ColumnLayout {
                    Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap
                           text: qsTr("DNS always through VPN"); color: theme.text; font.pixelSize: 14 }
                    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap
                           text: qsTr("Use the VPN for DNS requests FreeTunnel handles, including bypassed sites."); color: theme.textFaint; font.pixelSize: 12 }
                }
                Toggle { objectName: "dnsThroughVpnToggle"; accent: theme.accent; offColor: theme.toggleOff
                         checked: backend.dnsThroughVpn
                         onToggled: function(v) { backend.dnsThroughVpn = v } }
            }
            RowLayout {
                Layout.fillWidth: true; Layout.preferredHeight: Math.max(42, implicitHeight + 8)
                ColumnLayout {
                    Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap
                           text: qsTr("Look up my IP through VPN for calls"); color: theme.text; font.pixelSize: 14 }
                    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap
                           text: qsTr("WebRTC calls use the VPN to discover your public IP (STUN). Apps set to Bypass VPN keep their route."); color: theme.textFaint; font.pixelSize: 12 }
                }
                Toggle { objectName: "stunThroughVpnToggle"; accent: theme.accent; offColor: theme.toggleOff
                         checked: backend.stunThroughVpn
                         onToggled: function(v) { backend.stunThroughVpn = v } }
            }
            Item { Layout.preferredHeight: 16 }

            // ----- Excluded routes (subnets that bypass the tunnel) -----
            RowLayout { Layout.fillWidth: true; spacing: 10
                SectionLabel { Layout.fillWidth: true; Layout.minimumWidth: 0; elide: Text.ElideRight; theme: settingsRoot.theme; text: qsTr("Excluded routes") }
                // Every item fills, the links up to their own width (rounded up: the
                // layout deals in whole pixels, and 91 px for a 91.4 px word elides
                // it), and short of room they all narrow and elide. Capped at fixed
                // widths the links were cut in Russian («Вернуть по умолча…»); not
                // filling, they kept their width however little room was left, and
                // ran off the edge.
                Text { Layout.fillWidth: true; Layout.minimumWidth: 0; Layout.maximumWidth: Math.ceil(implicitWidth)
                       elide: Text.ElideRight
                       text: qsTr("Restore defaults"); font.pixelSize: 12
                       color: rdMa.containsMouse ? theme.text : theme.accent; font.underline: rdMa.containsMouse
                    // Asked first, like Clear all beside it: it replaces the whole
                    // list, and there is no undo.
                    MouseArea { id: rdMa; objectName: "restoreRoutes"; anchors.fill: parent; anchors.margins: -4; hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: shell.showConfirm(qsTr("Replace the excluded routes with the defaults?"),
                                                     qsTr("Replace"), function() { backend.restoreDefaultExcludedRoutes() }) } }
                Text { Layout.fillWidth: true; Layout.minimumWidth: 0; Layout.maximumWidth: Math.ceil(implicitWidth)
                    elide: Text.ElideRight
                    visible: backend.excludedRoutes.length > 0
                    text: qsTr("Clear all"); font.pixelSize: 12
                    color: clrRtMa.containsMouse ? Qt.lighter(theme.danger, 1.25) : theme.danger
                    font.underline: clrRtMa.containsMouse
                    MouseArea { id: clrRtMa; anchors.fill: parent; anchors.margins: -4; hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor; onClicked: shell.showConfirm(qsTr("Clear all excluded routes?"),
                        qsTr("Clear"), function(){ backend.clearExcludedRoutes() }) } }
            }
            Flow {
                Layout.fillWidth: true; spacing: 6
                visible: backend.excludedRoutes.length > 0
                Layout.topMargin: visible ? 6 : 0
                Repeater {
                    model: backend.excludedRoutes
                    Rectangle {
                        id: rtChip
                        required property string modelData
                        required property int index
                        radius: 13; color: theme.surface
                        implicitWidth: rlabel.width + 39; implicitHeight: 28
                        Text { id: rlabel; anchors.left: parent.left; anchors.leftMargin: 11
                               anchors.verticalCenter: parent.verticalCenter; text: rtChip.modelData
                               // Cut only where the row cannot hold it, not at a fixed 190 px
                               // with room to spare; the chip shows the name nowhere else.
                               width: Math.min(implicitWidth, rtChip.parent ? rtChip.parent.width - 39 : 190)
                               elide: Text.ElideRight
                               color: theme.text; font.pixelSize: 13 }
                        ChipX { theme: settingsRoot.theme; anchors.left: rlabel.right; anchors.leftMargin: 5
                                anchors.verticalCenter: parent.verticalCenter
                                onClicked: backend.removeExcludedRoute(rtChip.index) }
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true; Layout.preferredHeight: 36; radius: 8; Layout.topMargin: 6
                color: theme.inputBg; border.color: rtInput.activeFocus ? theme.accent : theme.inputBorder; border.width: 1
                TextInput {
                    id: rtInput
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                    verticalAlignment: TextInput.AlignVCenter; clip: true
                    font.pixelSize: 13; color: theme.text
                    onAccepted: { if (backend.addExcludedRoute(text)) text = "" }
                    Keys.onEscapePressed: focus = false
                }
                Text { anchors.left: parent.left; anchors.leftMargin: 12; anchors.verticalCenter: parent.verticalCenter
                       anchors.right: parent.right; anchors.rightMargin: 12; elide: Text.ElideRight
                       text: qsTr("IP or subnet (e.g. 10.0.0.0/8), then Enter"); color: theme.textFaint; font.pixelSize: 13
                       visible: rtInput.text.length === 0 && !rtInput.activeFocus }
            }
            Item { Layout.preferredHeight: 16 }

            SectionLabel { text: qsTr("Hotkeys"); theme: settingsRoot.theme }
            RowLayout { Layout.fillWidth: true; Layout.preferredHeight: Math.max(42, implicitHeight + 8)
                ColumnLayout {
                    Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight
                           text: qsTr("Enable"); color: theme.text; font.pixelSize: 14 }
                    // Wayland can't deliver global hotkeys — say so where it's off.
                    // Wrapped: cut short, it lost the part saying what to do.
                    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; visible: !backend.hotkeysSupported
                           text: qsTr("Not available under Wayland — use an X11/Xorg session")
                           color: theme.textFaint; font.pixelSize: 12 }
                }
                Toggle { accent: theme.accent; offColor: theme.toggleOff
                         enabled: backend.hotkeysSupported
                         checked: backend.hotkeysSupported && backend.hotkeysEnabled
                         onToggled: function(v){ backend.hotkeysEnabled = v } } }
            // The shortcut fields dim out while the feature is off or unavailable.
            Item { Layout.fillWidth: true; implicitHeight: hkCol.implicitHeight
                readonly property bool hkActive: backend.hotkeysSupported && backend.hotkeysEnabled
                opacity: hkActive ? 1.0 : 0.4
                Behavior on opacity { NumberAnimation { duration: 150 } }
                enabled: hkActive
                ColumnLayout { id: hkCol; anchors.left: parent.left; anchors.right: parent.right; spacing: 0
                    HotkeyField { label: qsTr("Toggle VPN"); value: backend.hotkeyToggle; shell: settingsRoot.shell; theme: settingsRoot.theme
                        unavailable: backend.unavailableHotkeys.indexOf("toggle") >= 0
                        onCaptured: function(s){ backend.hotkeyToggle = s } }
                    Sep { theme: settingsRoot.theme }
                    HotkeyField { label: qsTr("Connect"); value: backend.hotkeyConnect; shell: settingsRoot.shell; theme: settingsRoot.theme
                        unavailable: backend.unavailableHotkeys.indexOf("connect") >= 0
                        onCaptured: function(s){ backend.hotkeyConnect = s } }
                    Sep { theme: settingsRoot.theme }
                    HotkeyField { label: qsTr("Disconnect"); value: backend.hotkeyDisconnect; shell: settingsRoot.shell; theme: settingsRoot.theme
                        unavailable: backend.unavailableHotkeys.indexOf("disconnect") >= 0
                        onCaptured: function(s){ backend.hotkeyDisconnect = s } }
                }
            }
            Item { Layout.preferredHeight: 16 }
            SectionLabel { text: qsTr("Logging"); theme: settingsRoot.theme }
            RowLayout { Layout.fillWidth: true; Layout.preferredHeight: 42
                ColumnLayout {
                    Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight
                           text: qsTr("Enable logging"); color: theme.text; font.pixelSize: 14 }
                }
                Toggle { accent: theme.accent; offColor: theme.toggleOff; checked: backend.loggingEnabled
                         onToggled: function(v){ backend.loggingEnabled = v } } }
            RowLayout { Layout.fillWidth: true; Layout.preferredHeight: Math.max(42, implicitHeight + 8)
                enabled: backend.loggingEnabled
                opacity: backend.loggingEnabled ? 1 : 0.45
                ColumnLayout {
                    Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight
                           text: qsTr("Verbose logs"); color: theme.text; font.pixelSize: 14 }
                    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap
                           text: qsTr("full VPN core detail for debugging (noisy)"); color: theme.textFaint; font.pixelSize: 12 }
                }
                Toggle { accent: theme.accent; offColor: theme.toggleOff; checked: backend.verboseLogs
                         onToggled: function(v){ backend.verboseLogs = v } } }
            Item { Layout.preferredHeight: 16 }
            SectionLabel { text: qsTr("Maintenance"); theme: settingsRoot.theme }
            // Anchored, not in a RowLayout: layouts do not size a wrapping text's
            // height from its width, and gave it the height of fewer lines than it
            // had, eliding the rest.
            Item { Layout.fillWidth: true; Layout.preferredHeight: Math.max(42, updTxt.implicitHeight + 12)
                Item {
                    anchors.fill: parent
                    Text { id: updTxt; objectName: "updateStatus"
                           anchors.left: parent.left; anchors.right: updIcons.left; anchors.rightMargin: 6
                           anchors.verticalCenter: parent.verticalCenter
                           // Wrapped: the status is often a whole instruction ("finish
                           // installing it from the file manager…") or a reason, and
                           // on one line it was the part cut off.
                           wrapMode: Text.WordWrap; maximumLineCount: 6; elide: Text.ElideRight
                           // Surface the backend's status line (download %, error
                           // text, "Version X is available") while an update flow
                           // is active — the icons alone don't say what happened.
                           readonly property bool updActive: backend.updateState !== ""
                                                             && backend.updateState !== "current"
                           // A click does what the line offers, as the icon beside it
                           // does: check, download, retry. Nothing while a check or a
                           // download runs — it used to start a check mid-download,
                           // which then offered the same download a second time. And
                           // nothing once the update is downloaded: the installer or
                           // the folder has been opened, and a click only opened the
                           // release web page, which is not what the line says.
                           readonly property bool idle: backend.updateState === ""
                                                        || backend.updateState === "current"
                           readonly property bool actionable: backend.updateState !== "checking"
                                                              && backend.updateState !== "downloading"
                                                              && backend.updateState !== "ready"
                           text: (updActive && backend.updateMessage.length > 0)
                                 ? backend.updateMessage : qsTr("Check for updates")
                           font.pixelSize: 14
                           color: updTxtMa.containsMouse ? theme.accent : theme.text
                           font.underline: updTxtMa.containsMouse
                        // Over the words only: the text spans the row so that it can
                        // wrap, and a hover or click far to the right of a short
                        // "Check for updates" acted on it.
                        MouseArea { id: updTxtMa; hoverEnabled: true
                                    width: Math.ceil(updTxt.contentWidth); height: updTxt.height
                                    enabled: updTxt.actionable
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: updTxt.idle ? backend.checkForUpdates() : backend.openLatestRelease() } }
                    Row {
                        id: updIcons
                        spacing: 5
                        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                        Text {
                            visible: backend.updateState === "current"
                            text: "✓"; font.pixelSize: 14; color: theme.success
                        }
                        // One arrow for the update. ↓ offers the download: under the
                        // pointer it bends round into ↻, and straightens again if the
                        // pointer leaves without a click. Clicked, it stays ↻ and turns
                        // while the update comes down. After a failure ↻ offers to try
                        // again, and ↗ opens the page of a release with nothing for
                        // this platform. A check shows hopping dots instead: it is
                        // waiting on an answer, with nothing yet to download.
                        // The hit area stays where it is: a MouseArea inside a moving
                        // glyph left and re-entered it under a pointer held still.
                        Item {
                            id: updIcon
                            objectName: "updateIcon"
                            readonly property bool busy: offer === "checking" || offer === "downloading"
                            // What a click does, which is what the slot shows.
                            readonly property string offer: backend.updateState === "available" ? "download"
                                  : backend.updateState === "error" ? (backend.updateErrorOpensPage ? "page" : "retry")
                                  : backend.updateState === "checking" ? "checking"
                                  : backend.updateState === "downloading" ? "downloading" : ""
                            visible: offer !== ""
                            implicitWidth: 20; implicitHeight: 20
                            UpdateArrow {
                                id: updArrow
                                objectName: "updateArrow"
                                anchors.fill: parent
                                theme: settingsRoot.theme
                                visible: updIcon.offer === "download" || updIcon.offer === "retry"
                                         || updIcon.offer === "downloading"
                                bend: updIcon.offer === "download" && !updIconMa.containsMouse ? 0 : 1
                                // Shown as it is when it appears, and animated only once it
                                // is on screen: from the shape a hidden arrow was left in,
                                // it came in as a straight arrow swinging round into place.
                                // A Timer of its own rather than Qt.callLater: it goes with
                                // the arrow, and a call left queued when the page was closed
                                // ran against nothing.
                                property bool settled: false
                                Timer { id: settleTimer; interval: 0; onTriggered: updArrow.settled = updArrow.visible }
                                onVisibleChanged: {
                                    settled = false
                                    if (visible)
                                        settleTimer.restart()
                                }
                                Component.onCompleted: settleTimer.restart()
                                Behavior on bend {
                                    enabled: updArrow.settled
                                    NumberAnimation { duration: 320; easing.type: Easing.OutCubic }
                                }
                                // Retry leans a little the way it goes.
                                turn: updIcon.offer === "retry" && updIconMa.containsMouse ? 45 : 0
                                Behavior on turn { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                                spinning: updIcon.offer === "downloading"
                                // The colour of the line beside it; the bend is its hover.
                                color: theme.text
                            }
                            BusyDots {
                                objectName: "updateChecking"
                                anchors.centerIn: parent; anchors.verticalCenterOffset: 2
                                theme: settingsRoot.theme
                                visible: updIcon.offer === "checking"
                            }
                            Text {
                                anchors.centerIn: parent
                                visible: updIcon.offer === "page"
                                text: "↗"; font.pixelSize: 17
                                color: updIconMa.containsMouse ? theme.accent : theme.text
                            }
                            MouseArea { id: updIconMa; anchors.fill: parent; anchors.margins: -6
                                        hoverEnabled: true; enabled: !updIcon.busy
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: backend.openLatestRelease() }
                        }
                        Text {
                            visible: backend.updateState === "" || backend.updateState === "current"
                            text: backend.appVersion
                            color: theme.textFaint; font.pixelSize: 13
                        }
                    }
                }
            }
            Item { Layout.preferredHeight: 14 }
            // Footer: project names link to their repos. Allowed to be narrower than
            // it would like: an item that does not fill has its full width as its
            // minimum, and in a column that minimum became every row's, so a wide
            // font here pushed each row on the page past its right edge.
            Row { Layout.alignment: Qt.AlignHCenter; spacing: 0
                  Layout.fillWidth: true; Layout.minimumWidth: 0; Layout.maximumWidth: implicitWidth
                  clip: true
                Text { text: "FreeTunnel " + backend.appVersion; font.pixelSize: 12
                       color: ftMa.containsMouse ? theme.accent : theme.textFaint; font.underline: ftMa.containsMouse
                       MouseArea { id: ftMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                           onClicked: backend.openUrl("https://github.com/dimmmmmmmer/freetunnel") } }
                Text { text: "  ·  "; color: theme.textFaint; font.pixelSize: 12 }
                Text { text: qsTr("TrustTunnel core ") + backend.coreVersion; font.pixelSize: 12
                       color: ttMa.containsMouse ? theme.accent : theme.textFaint; font.underline: ttMa.containsMouse
                       MouseArea { id: ttMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                           onClicked: backend.openUrl("https://github.com/TrustTunnel/TrustTunnelClient") } }
            }
            Item { Layout.preferredHeight: 14 }
        }
    }

}
