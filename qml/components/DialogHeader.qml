import QtQuick

Item {
    id: header
    required property var theme
    property string title: ""
    property alias backName: backMouse.objectName
    signal back()
    width: parent ? parent.width : 0
    height: 48
    Text {
        id: arrow
        anchors.left: parent.left; anchors.leftMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        text: "←"; font.pixelSize: 20
        color: backMouse.containsMouse || activeFocus ? header.theme.text : header.theme.textDim
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Back")
        Accessible.onPressAction: header.back()
        Keys.onSpacePressed: header.back()
        Keys.onReturnPressed: header.back()
        Keys.onEnterPressed: header.back()
        MouseArea {
            id: backMouse
            anchors.fill: parent; anchors.margins: -6
            hoverEnabled: true; cursorShape: Qt.PointingHandCursor
            onClicked: header.back()
        }
    }
    Text {
        anchors.left: arrow.right; anchors.leftMargin: 12
        anchors.right: parent.right; anchors.rightMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        text: header.title; color: header.theme.text; elide: Text.ElideRight
        font.pixelSize: 15; font.weight: Font.Medium
    }
}
