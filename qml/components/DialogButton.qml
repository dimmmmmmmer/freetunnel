import QtQuick

Rectangle {
    id: button
    required property var theme
    property alias text: buttonText.text
    property bool primary: false
    signal clicked()
    implicitWidth: Math.max(80, buttonText.implicitWidth + 24)
    implicitHeight: 34; radius: 8
    color: primary ? (pointer.containsMouse ? Qt.darker(button.theme.accent, 1.12) : button.theme.accent)
                   : pointer.containsMouse ? button.theme.surfaceHover : button.theme.surface
    Behavior on color { ColorAnimation { duration: 120 } }
    border.color: activeFocus ? button.theme.text : primary ? "transparent" : button.theme.border
    opacity: enabled ? 1 : 0.45
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()
    Keys.onSpacePressed: clicked()
    Text {
        id: buttonText; anchors.centerIn: parent; font.pixelSize: 14
        color: parent.primary ? button.theme.accentText : button.theme.text
    }
    MouseArea {
        id: pointer; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
        onClicked: parent.clicked()
    }
}
