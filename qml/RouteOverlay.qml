import QtQuick
import QtQuick.Layouts
import "components"

Item {
    id: dialog
    required property var shell
    required property var backend
    required property var theme
    anchors.fill: parent
    property var result: null
    function check() { result = backend.checkRoute(field.text) }
    function reason() {
        if (!result) return ""
        switch (result.reason) {
        case "manual": return qsTr("Manual rule · %1").arg(result.detail)
        case "geo": return qsTr("Geo list · %1").arg(result.detail)
        case "off": return qsTr("Split tunneling is off")
        case "limit": return qsTr("Geo lists exceed the size limit")
        case "fallback": return qsTr("No usable VPN rules")
        case "default": return qsTr("Default route")
        default: return qsTr("Enter a domain or a single IP address")
        }
    }
    Rectangle {
        anchors.fill: parent; color: "#000000"; opacity: 0.45
        MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: dialog.shell.overlay = "" }
    }
    Shortcut {
        sequence: "Escape"; enabled: !dialog.shell.windowPopupOpen
        onActivated: dialog.shell.overlay = ""
    }
    Rectangle {
        id: card
        width: Math.min(parent.width - 28, 372)
        height: Math.min(parent.height - dialog.shell.titlebarSafeTop - 12, header.height + form.implicitHeight + 16)
        x: (parent.width - width) / 2
        y: Math.max(dialog.shell.titlebarSafeTop, (parent.height - height) / 2)
        radius: 14; color: theme.bg; border.color: theme.border
        PopupShadow { radius: card.radius; strength: theme.dark ? 0.5 : 0.2 }
        MouseArea { anchors.fill: parent; onClicked: card.forceActiveFocus() }
        DialogHeader {
            id: header; theme: dialog.theme; backName: "routeBack"; title: qsTr("Check route")
            onBack: dialog.shell.overlay = ""
        }
        Flickable {
            anchors { left: parent.left; right: parent.right; top: header.bottom; bottom: parent.bottom
                      leftMargin: 18; rightMargin: 18; bottomMargin: 16 }
            contentWidth: width; contentHeight: form.implicitHeight; clip: true
            ColumnLayout {
                id: form; width: parent.width; spacing: 10
                Text {
                    Layout.fillWidth: true; elide: Text.ElideRight; textFormat: Text.PlainText
                    text: qsTr("Profile · %1").arg(dialog.backend.activeProfile === "Default" ? qsTr("Default") : dialog.backend.activeProfile)
                    color: theme.textDim; font.pixelSize: 13
                }
                RowLayout {
                    Layout.fillWidth: true; spacing: 8
                    Field {
                        id: field; objectName: "routeDomain"; spacing: 0
                        Layout.fillWidth: true; Layout.minimumWidth: 0; placeholder: qsTr("Domain or IP address")
                        textColor: theme.text; fieldBg: theme.inputBg; fieldBorder: theme.inputBorder
                        fieldFocus: theme.accent; placeholderColor: theme.textFaint
                        Component.onCompleted: input.forceActiveFocus()
                        onTextChanged: dialog.result = null
                        Connections { target: field.input; function onAccepted() { dialog.check() } }
                    }
                    DialogButton {
                        objectName: "routeSubmit"; implicitHeight: 34; theme: dialog.theme
                        primary: true; text: qsTr("Check"); onClicked: dialog.check()
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 4; visible: !!dialog.result
                    Text {
                        objectName: "routeDecision"
                        visible: !!dialog.result && dialog.result.vpn !== undefined
                        text: visible ? (dialog.result.vpn ? qsTr("Through VPN") : qsTr("Bypass VPN")) : ""
                        color: theme.text; font.pixelSize: 15; font.weight: Font.Medium
                    }
                    Text {
                        Layout.fillWidth: true; text: dialog.reason(); wrapMode: Text.Wrap
                        textFormat: Text.PlainText; font.pixelSize: 13
                        color: dialog.result && !dialog.result.reason ? theme.danger : theme.textDim
                    }
                }
                Text {
                    Layout.fillWidth: true; wrapMode: Text.Wrap; font.pixelSize: 12; color: theme.textDim
                    text: qsTr("Only rules matching this domain or IP address are checked.")
                }
            }
        }
    }
}
