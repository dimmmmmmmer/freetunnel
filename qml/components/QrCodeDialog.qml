import QtQuick
import QtQuick.Window

// A config's deep link as a QR code, for a phone to scan (the Android app's Scan QR
// code, first in its + menu): the Configs page's export menu opens it with the
// modules Backend::configQrCode made. Window level and modal, as ConfirmDialog is,
// and dismissed with Back, Escape, Return, or a click on the dim.
//
// The code is always dark on white, whatever the theme: a phone's scanner looks
// for dark modules on a light ground, and a dark theme's light-on-dark code is one
// that many of them do not read. It sits in a white square with the four-module
// quiet zone the standard asks for, so the card's colour never touches it.
Item {
    id: qd
    required property var theme
    required property var shell
    readonly property int safeTop: shell.titlebarSafeTop
    // What the card says over the code: the config's name, quoted.
    property string title: ""
    // Modules a side, and the modules row by row, '1' dark (see QrMatrix.h).
    property int size: 0
    property string modules: ""
    anchors.fill: parent
    visible: false
    z: 2000

    property Item focusBefore: null
    function open() {
        if (!visible)
            focusBefore = Window.activeFocusItem
        visible = true
        qrBack.forceActiveFocus()
        qrCanvas.requestPaint()
    }
    function close() { visible = false }
    onVisibleChanged: {
        if (visible)
            return
        // The link holds the password: nothing of it stays in the item once the
        // code is off the screen.
        modules = ""
        size = 0
        const back = focusBefore
        focusBefore = null
        if (back && back.visible && back.enabled)
            back.forceActiveFocus()
    }
    onModulesChanged: qrCanvas.requestPaint()

    // Whole pixels a module, so that every module is the same size and its edges
    // are sharp: a scanner reads a blurred or uneven grid badly. As large as the
    // window leaves room for, with the same title-bar and bottom insets as the editor.
    readonly property int quiet: 4
    readonly property real cardRoom: height - safeTop - 12
    readonly property real codeRoom: cardRoom - 24 - 2 * qrCol.spacing - qrHeader.height - qrHint.implicitHeight
    readonly property int modulePx: size <= 0 ? 0
            : Math.max(1, Math.min(12, Math.floor(Math.min(qrCol.width, codeRoom) / (size + 2 * quiet))))
    readonly property int codePx: modulePx * (size + 2 * quiet)

    Rectangle { anchors.fill: parent; color: "#000000"; opacity: 0.45
        MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: qd.close()
                    onWheel: function(wheel) { wheel.accepted = true } } }
    Rectangle {
        id: qrCard
        objectName: "qrCard"
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(qd.safeTop, Math.floor((parent.height - height) / 2))
        // Allow three pixels per module even for the largest QR on a roomy window.
        width: Math.min(parent.width - 28, Math.max(420, Math.min(qd.cardRoom, 584)))
        height: qrCol.implicitHeight + 24
        radius: 14; color: theme.bg; border.color: theme.border; border.width: 1
        // A click on the card is not one on the dim behind it.
        MouseArea { anchors.fill: parent }
        Column {
            id: qrCol; width: parent.width - 28; anchors.centerIn: parent; spacing: 12
            Item {
                id: qrHeader
                width: parent.width; height: Math.max(24, qrTitle.implicitHeight)
                Text {
                    id: qrBack
                    objectName: "qrBack"
                    anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter
                    text: "←"; font.pixelSize: 20
                    color: qrBackMa.containsMouse || activeFocus ? theme.text : theme.textDim
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Back")
                    Accessible.onPressAction: qd.close()
                    Keys.onSpacePressed: qd.close()
                    MouseArea { id: qrBackMa; anchors.fill: parent; anchors.margins: -6
                                hoverEnabled: true; onClicked: qd.close() }
                }
                Text {
                    id: qrTitle; objectName: "qrTitle"
                    anchors.left: qrBack.right; anchors.leftMargin: 12; anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter; wrapMode: Text.Wrap
                    textFormat: Text.PlainText; maximumLineCount: 2; elide: Text.ElideRight
                    text: qd.title; color: theme.text; font.pixelSize: 15; font.weight: Font.Medium
                }
            }
            Rectangle {
                objectName: "qrCode"
                anchors.horizontalCenter: parent.horizontalCenter
                width: qd.codePx; height: qd.codePx; color: "#ffffff"
                Canvas {
                    id: qrCanvas
                    anchors.fill: parent
                    antialiasing: false
                    onPaint: {
                        const ctx = getContext("2d")
                        ctx.reset()
                        ctx.fillStyle = "#ffffff"
                        ctx.fillRect(0, 0, width, height)
                        const n = qd.size, px = qd.modulePx, m = qd.modules
                        if (n <= 0 || px <= 0 || m.length !== n * n)
                            return
                        ctx.fillStyle = "#000000"
                        const off = qd.quiet * px
                        for (let y = 0; y < n; ++y) {
                            // A run of dark modules in a row is one rectangle.
                            let x = 0
                            while (x < n) {
                                if (m.charAt(y * n + x) !== "1") { ++x; continue }
                                let end = x
                                while (end < n && m.charAt(y * n + end) === "1") ++end
                                ctx.fillRect(off + x * px, off + y * px, (end - x) * px, px)
                                x = end
                            }
                        }
                    }
                }
            }
            Text { id: qrHint; objectName: "qrHint"; width: parent.width; wrapMode: Text.Wrap
                   horizontalAlignment: Text.AlignHCenter
                   text: qsTr("Scan with FreeTunnel on Android")
                   color: theme.textDim; font.pixelSize: 12 }
        }
    }
    // escapeOwner as in ConfirmDialog: a question that comes up over this card (a
    // deep link can put one there unprompted) takes the keys while it is up, and
    // two enabled shortcuts on one key make Qt run neither.
    property bool escapeOwner: true
    Shortcut { sequences: ["Escape", "Return", "Enter"]; enabled: qd.visible && qd.escapeOwner; onActivated: qd.close() }
    // Tab stays in it, as in ConfirmDialog: the page under the dim is out of reach.
    Keys.onTabPressed: function(e) { e.accepted = true }
    Keys.onBacktabPressed: function(e) { e.accepted = true }
}
