import QtQuick
import QtQuick.Layouts
import "../components"

Item {
    id: homeRoot
    required property var shell
    required property var backend
    required property var theme
    // The speed tiles and the graph over them are one height.
    readonly property int tileHeight: 44
    readonly property bool showTotals: !backend.connected && !backend.connecting && !backend.disconnecting
                                       && !!backend.lastSession.duration

    function volume(bytes) {
        if (bytes < 1000) return bytes + qsTr(" B")
        if (bytes < 1000000) return (bytes / 1000).toFixed(1) + qsTr(" KB")
        if (bytes < 1000000000) return (bytes / 1000000).toFixed(1) + qsTr(" MB")
        if (bytes < 1000000000000) return (bytes / 1000000000).toFixed(1) + qsTr(" GB")
        return (bytes / 1000000000000).toFixed(1) + qsTr(" TB")
    }

    // How far above the bottom the window's toast sits here. In the middle of the
    // gap between the config selector and the graph over the tiles when it fits
    // there; failing that, a one-line one over the graph, which it hides and which
    // is no control; a longer one covers the tiles, whole, and not the selector,
    // the one thing here people click. Across the middle of the tiles, where it
    // used to sit, it cut their labels in half.
    function toastMargin(toastHeight) {
        var tilesTop = speedRow.anchors.bottomMargin + speedRow.height
        var graphTop = tilesTop + 8 + speedGraph.height
        var gapTop = height - (homeCol.parent.y + homeCol.y + homeCol.height)
        var room = gapTop - graphTop
        if (toastHeight + 8 <= room)
            return graphTop + (room - toastHeight) / 2
        return toastHeight <= speedGraph.height ? tilesTop + 8 + (speedGraph.height - toastHeight) / 2
                                                : speedRow.anchors.bottomMargin
    }

    // The picker is placed and sized when it opens; a resize would leave it
    // hanging away from the selector it belongs to.
    onWidthChanged: cfgPopup.open = false
    onHeightChanged: cfgPopup.open = false

    // The last minute of speeds over the tiles, as wide as both: download filled,
    // upload a line, the newest at the right edge. A minute fills the width; until
    // then the lines start part of the way in. The tiles say the numbers.
    Rectangle {
        id: speedGraph
        objectName: "speedGraph"
        anchors.horizontalCenter: speedRow.horizontalCenter
        anchors.bottom: speedRow.top; anchors.bottomMargin: 8
        width: speedRow.width
        height: homeRoot.tileHeight
        radius: 8; color: theme.tile
        readonly property int capacity: 60 // a minute, a reading a second
        Text {
            objectName: "sessionSummary"
            anchors.centerIn: parent
            visible: homeRoot.showTotals
            text: visible ? qsTr("Last session  ·  %1").arg(backend.lastSession.duration) : ""
            color: theme.textDim; font.pixelSize: 13
        }
        HoverHandler { id: graphHover; enabled: backend.connected }
        Rectangle {
            objectName: "sessionPeaks"
            visible: graphHover.hovered && backend.connected && backend.downHistory.length > 0
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.top; anchors.bottomMargin: 5
            width: parent.width; height: 28; radius: 8; color: theme.surface
            Text {
                anchors.centerIn: parent
                text: qsTr("Peak  ↓ %1  ↑ %2 MB/s").arg(backend.peakDown).arg(backend.peakUp)
                font.pixelSize: 12; color: theme.text
            }
        }
        Canvas {
            id: graphCanvas
            visible: !homeRoot.showTotals
            onVisibleChanged: if (visible) requestPaint()
            anchors.fill: parent
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            Connections {
                target: homeRoot.backend
                function onTick() { graphCanvas.requestPaint() }
            }
            // The theme's colours change with light and dark.
            property color downColor: homeRoot.theme.success
            property color upColor: homeRoot.theme.textDim
            onDownColorChanged: requestPaint()
            onUpColorChanged: requestPaint()
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                var down = homeRoot.backend.downHistory, up = homeRoot.backend.upHistory
                var n = down.length
                if (n < 2) return
                var pad = 4
                var left = pad, right = width - pad, top = pad, bottom = height - pad
                var step = (right - left) / (speedGraph.capacity - 1)
                var x0 = right - (n - 1) * step
                var scale = homeRoot.backend.historyScale
                function yOf(v) { return bottom - (bottom - top) * Math.min(1, v / scale) }
                function trace(values) {
                    ctx.beginPath()
                    for (var i = 0; i < n; ++i) {
                        if (i === 0) ctx.moveTo(x0, yOf(values[i]))
                        else ctx.lineTo(x0 + i * step, yOf(values[i]))
                    }
                }
                ctx.lineWidth = 1.5; ctx.lineJoin = "round"; ctx.lineCap = "round"
                var c = downColor
                // Under what came in, a faint fill down to the baseline.
                trace(down)
                ctx.lineTo(right, bottom); ctx.lineTo(x0, bottom); ctx.closePath()
                ctx.fillStyle = Qt.rgba(c.r, c.g, c.b, 0x2E / 255)
                ctx.fill()
                trace(down)
                ctx.strokeStyle = c
                ctx.stroke()
                trace(up)
                ctx.strokeStyle = upColor
                ctx.stroke()
            }
        }
    }
    // Speed badges pinned to the bottom — independent of the logo/config block.
    RowLayout {
        id: speedRow
        objectName: "speedTiles"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 44
        spacing: 12
        Repeater {
            // Constant model — the live values are bound *inside* the delegate.
            // Putting backend.downSpeed/upSpeed in the model instead made the
            // model a fresh array on every tick (1 Hz), tearing both tiles down
            // and rebuilding them each second.
            model: [ { up: false, a: "↓" }, { up: true, a: "↑" } ]
            Rectangle {
                id: speedTile
                required property var modelData
                Layout.preferredWidth: 116; Layout.preferredHeight: homeRoot.tileHeight; radius: 8; color: theme.tile
                Row {
                    anchors.centerIn: parent; spacing: 5
                    Text { anchors.verticalCenter: parent.verticalCenter
                           text: speedTile.modelData.a
                           color: speedTile.modelData.up ? theme.textDim : theme.success; font.pixelSize: 14 }
                    Text { anchors.verticalCenter: parent.verticalCenter
                           text: homeRoot.showTotals
                                 ? homeRoot.volume(speedTile.modelData.up ? backend.lastSession.up : backend.lastSession.down)
                                 : (speedTile.modelData.up ? backend.upSpeed : backend.downSpeed) + qsTr(" MB/s")
                           color: theme.text; font.pixelSize: 15; font.weight: Font.Medium }
                }
            }
        }
    }
    // Logo + status + config sit above the graph; hero height follows content.
    Item {
        anchors.left: parent.left; anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: speedGraph.top; anchors.bottomMargin: 22
        ColumnLayout {
            id: homeCol
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: 6
            width: parent.width
            spacing: 0
            Item {
                id: hero
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 200
                Layout.preferredHeight: heroCol.height
                // Glides with the logo: the status line under it comes and goes at
                // the start and end of a session, and without this the selector
                // below jumped 12 px in one frame while the logo slid.
                Behavior on Layout.preferredHeight { NumberAnimation { duration: 280; easing.type: Easing.OutCubic } }
                readonly property bool sessionActive: backend.connected || backend.connecting || backend.disconnecting
                property int seconds: 0
                readonly property bool counting: backend.networkRules.active
                    && (backend.networkStatus === "delay" || backend.networkStatus === "stopDelay")
                Timer {
                    running: hero.counting && hero.visible
                    repeat: true; interval: 250; triggeredOnStart: true
                    onTriggered: hero.seconds = backend.networkSeconds()
                }
                readonly property string notice: {
                    if (sessionActive || backend.activeIndex < 0 || !backend.networkRules.active) return ""
                    switch (backend.networkStatus) {
                    case "manual": return qsTr("Manual mode until the network changes")
                    case "unselected": return qsTr("This network is not selected for VPN")
                    case "bypass": return qsTr("This network bypasses VPN")
                    case "delay": return seconds > 0 ? qsTr("Connecting in %1 s").arg(seconds) : qsTr("Waiting to connect to VPN")
                    case "waiting": return qsTr("Waiting for a network")
                    case "unknown": return qsTr("Wi-Fi name unavailable")
                    default: return ""
                    }
                }
                readonly property bool showStatus: sessionActive || notice.length > 0
                Column {
                    id: heroCol
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 6
                    Item {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 132; height: 132
                        // The connecting pulse is this box's, and the press is the
                        // logo's own. On one property, the press's Behavior restarted
                        // on every frame of the pulse and held the logo still: it
                        // never pulsed at all.
                        scale: pulse.value
                        Image {
                            id: heroLogo
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: hero.showStatus ? 0 : 12
                            Behavior on y { NumberAnimation { duration: 280; easing.type: Easing.OutCubic } }
                            source: "qrc:/assets/logo.svg"; width: 132; height: 132
                            sourceSize: Qt.size(264, 264)
                            opacity: backend.connected ? 1.0 : ((backend.connecting || backend.disconnecting) ? 0.7 : 0.5)
                            Behavior on opacity { NumberAnimation { duration: 220 } }
                            scale: heroMa.pressed ? 0.96 : 1.0
                            Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                            QtObject {
                                id: pulse; objectName: "connectPulse"; property real value: 1.0
                            }
                            SequentialAnimation {
                                running: backend.connecting || backend.disconnecting; loops: Animation.Infinite
                                // Stopped anywhere in its swing, it eases back to size.
                                onRunningChanged: running ? pulseSettle.stop() : pulseSettle.start()
                                NumberAnimation { target: pulse; property: "value"; to: 1.05; duration: 750; easing.type: Easing.InOutSine }
                                NumberAnimation { target: pulse; property: "value"; to: 0.97; duration: 750; easing.type: Easing.InOutSine }
                            }
                            NumberAnimation { id: pulseSettle; target: pulse; property: "value"; to: 1.0
                                              duration: 120; easing.type: Easing.OutCubic }
                            // Green while connected, as the tray icon is: the same
                            // mark, logo-green.svg, faded in over the grey one so it
                            // moves, pulses and shrinks with it.
                            Image {
                                objectName: "connectedLogo"
                                anchors.fill: parent
                                source: "qrc:/assets/logo-green.svg"
                                sourceSize: Qt.size(264, 264)
                                opacity: backend.connected && !backend.disconnecting ? 1.0 : 0.0
                                visible: opacity > 0
                                Behavior on opacity { NumberAnimation { duration: 220 } }
                            }
                        }
                        // The logo, not the whole hero: the hero is wider than the
                        // logo and holds the session line under it, and a click on
                        // the timer, or beside the logo, disconnected.
                        MouseArea {
                            id: heroMa
                            objectName: "connectionLogo"
                            anchors.fill: parent
                            onClicked: {
                                // With nothing to connect, the way to something: the
                                // add menu, as the line under the logo offers. It
                                // said "Select a config first", with none to select.
                                if (backend.configs.length === 0 && !hero.sessionActive) {
                                    shell.openAddMenu = true
                                    shell.currentPage = 1
                                    return
                                }
                                backend.toggle()
                            }
                            // Handled, so the second click of a double-click is not a second
                            // toggle. People double-click anything that looks like an icon,
                            // and it connected and at once cancelled.
                            onDoubleClicked: {}
                        }
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: hero.showStatus
                        opacity: hero.showStatus ? 1.0 : 0.0
                        Behavior on opacity { NumberAnimation { duration: 220 } }
                        text: backend.disconnecting ? qsTr("Disconnecting…")
                              : backend.connecting ? qsTr("Connecting…")
                              : backend.connected && backend.networkStatus === "stopDelay" && hero.seconds > 0
                                ? qsTr("Disconnecting in %1 s").arg(hero.seconds)
                              : (backend.connected ? backend.sessionTime : hero.notice)
                        color: theme.textDim
                        font.pixelSize: 15; font.weight: Font.Medium
                    }
                    Text {
                        objectName: "networkResume"
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: backend.networkRules.active && backend.networkManual && !backend.connecting && !backend.disconnecting
                        topPadding: 5; font.pixelSize: 13
                        text: qsTr("Return to automatic mode")
                        color: resumeMouse.containsMouse || activeFocus ? theme.text : theme.accent
                        activeFocusOnTab: visible
                        Accessible.role: Accessible.Button; Accessible.name: text
                        Accessible.onPressAction: backend.resumeNetworkRules()
                        Keys.onReturnPressed: backend.resumeNetworkRules()
                        Keys.onSpacePressed: backend.resumeNetworkRules()
                        MouseArea {
                            id: resumeMouse; anchors.fill: parent; anchors.margins: -4
                            hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: backend.resumeNetworkRules()
                        }
                    }
                }
            }
            Item { Layout.preferredHeight: 22 }
            Item {
                id: cfgSel
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: cfgRow.implicitWidth; implicitHeight: cfgRow.implicitHeight
                Row { id: cfgRow; spacing: 6
                    Item {
                        id: cfgLabelBlock
                        implicitHeight: 24
                        implicitWidth: cfgLabelRow.implicitWidth
                        // The arrow follows the text as painted, so an elided name keeps it
                        // as close as a whole one does.
                        Item {
                            id: cfgLabelRow
                            anchors.verticalCenter: parent.verticalCenter
                            implicitWidth: Math.ceil(cfgLabel.contentWidth)
                                           + (cfgArrow.visible ? 6 + cfgArrow.implicitWidth : 0)
                            implicitHeight: cfgLabel.implicitHeight
                            Text {
                                id: cfgLabel
                                objectName: "activeConfigLabel"
                                property color labelColor: cfgSelMa.containsMouse ? theme.accent : theme.text
                                text: backend.configs.length > 0 ? backend.activeConfig : qsTr("Add a config")
                                // As much of the page as the selector's other parts leave,
                                // not a fixed 260 px that cut names the window had room for.
                                width: Math.min(implicitWidth,
                                                homeRoot.width - 36 - 6 - cfgArrow.implicitWidth - 6 - 22)
                                elide: Text.ElideRight
                                color: labelColor
                                font.underline: cfgSelMa.containsMouse
                                font.pixelSize: 15; font.weight: Font.Medium
                            }
                            DropdownArrow {
                                id: cfgArrow; objectName: "activeConfigArrow"
                                x: Math.ceil(cfgLabel.contentWidth) + 6
                                anchors.verticalCenter: cfgLabel.verticalCenter
                                visible: backend.configs.length > 0
                                color: cfgLabel.labelColor
                            }
                        }
                        MouseArea { id: cfgSelMa; anchors.fill: parent; hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        // Straight to the add menu: the Configs page alone
                                        // needed a second click on its own "Add a config".
                                        // The flag first: setting the page loads it at once.
                                        if (backend.configs.length === 0) {
                                            shell.openAddMenu = true
                                            shell.currentPage = 1
                                            return
                                        }
                                        if (!cfgPopup.open) {
                                            // As wide as the longest name needs, within the
                                            // page: a fixed 250 px left a broad empty band
                                            // around short names and still cut long ones.
                                            var widest = 0
                                            for (var i = 0; i < backend.configs.length; ++i) {
                                                pickerMetrics.text = backend.configs[i]
                                                widest = Math.max(widest, pickerMetrics.advanceWidth)
                                            }
                                            cfgPopup.width = Math.min(homeRoot.width - 16,
                                                                      Math.max(140, Math.ceil(widest) + 30))
                                            var p = cfgSel.mapToItem(homeRoot, 0, 0)
                                            cfgPopup.x = Math.max(8, Math.min(homeRoot.width - cfgPopup.width - 8,
                                                                              p.x + cfgSel.width / 2 - cfgPopup.width / 2))
                                            cfgPopup.y = p.y + cfgSel.height + 6
                                        }
                                        cfgPopup.open = !cfgPopup.open
                                    } }
                    }
                    Rectangle {
                        visible: backend.configs.length > 0
                        anchors.verticalCenter: parent.verticalCenter
                        width: 22; height: 22; radius: 6
                        // Fade out to a transparent surface (same RGB, 0 alpha) so the
                        // hover animation doesn't flash dark by lerping from black.
                        color: addCfgMa.containsMouse ? theme.surface : Qt.rgba(theme.surface.r, theme.surface.g, theme.surface.b, 0)
                        Behavior on color { ColorAnimation { duration: 120 } }
                        Item { anchors.centerIn: parent; width: 14; height: 14
                            Rectangle { anchors.centerIn: parent; width: 10; height: 1.6; radius: 1; color: theme.accent }
                            Rectangle { anchors.centerIn: parent; width: 1.6; height: 10; radius: 1; color: theme.accent }
                        }
                        // An arrow, not a hand, as on every other button: the hand
                        // is for links (see WindowControls).
                        MouseArea { id: addCfgMa; objectName: "addConfigButton"; anchors.fill: parent; hoverEnabled: true
                                    onClicked: { shell.openAddMenu = true; shell.currentPage = 1 } }
                    }
                }
            }
        }
    }
    // Click-away backdrop + Esc to dismiss the config picker. It takes hover too,
    // so what it covers does not light up for a click that only closes the picker.
    MouseArea { anchors.fill: parent; z: 90; visible: cfgPopup.open; hoverEnabled: true
                onClicked: cfgPopup.open = false }
    // Stand down while a window-level popup or confirm dialog is up: it owns
    // Escape then, and two enabled shortcuts on one key make Qt report the press
    // as ambiguous, so Escape would do nothing at all — including not closing the
    // dialog the user is actually looking at.
    Shortcut { sequence: "Escape"; enabled: cfgPopup.open && !shell.windowPopupOpen
               onActivated: cfgPopup.open = false }
    // Config names are single lines, so TextMetrics measures them right.
    TextMetrics { id: pickerMetrics; font.pixelSize: 14 }
    // Config picker dropdown, anchored under the selector.
    Rectangle {
        id: cfgPopup
        objectName: "configPicker"
        property bool open: false
        visible: opacity > 0; z: 100
        opacity: open ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 130 } }
        transform: Translate { y: cfgPopup.open ? 0 : -8
                               Behavior on y { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } } }
        width: 140
        height: picker.height + 12
        radius: 10; color: theme.bg; border.color: theme.border; border.width: 1
        PopupShadow { radius: parent.radius; strength: theme.dark ? 0.5 : 0.2 }
        Column {
            anchors.fill: parent; anchors.margins: 5
            ListView {
                id: picker; width: parent.width
                height: Math.min(contentHeight, 3 * 40); clip: true
                model: backend.configs
                delegate: Rectangle {
                    required property int index
                    required property string modelData
                    width: picker.width; height: 40; radius: 6
                    color: pma.containsMouse ? theme.surface : theme.bg
                    Behavior on color { ColorAnimation { duration: 120 } }
                    Text { anchors.verticalCenter: parent.verticalCenter; x: 10
                           width: parent.width - 20; elide: Text.ElideRight
                           text: parent.modelData
                           color: parent.index === backend.activeIndex ? theme.accent : theme.text
                           font.pixelSize: 14 }
                    MouseArea { id: pma; anchors.fill: parent; hoverEnabled: true
                                onClicked: { backend.selectConfig(parent.index); cfgPopup.open = false } }
                }
            }
        }
    }
}
