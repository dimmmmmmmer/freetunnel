import QtQuick
import QtQuick.Layouts
import "components"

Item {
    id: dialog
    required property var shell
    required property var backend
    required property var theme
    anchors.fill: parent
    objectName: "networkDialog"

    // Detach the draft from the live settings. Back and Escape discard both lists.
    property var draft: ({})
    property var selected: draft.through ? draft.included : draft.excluded
    property string error: ""
    property bool reading: false
    Component.onCompleted: {
        const saved = backend.networkRules
        draft = { active: saved.active, through: saved.through, delaySeconds: saved.delaySeconds ?? 10,
                  included: copyList(saved.included), excluded: copyList(saved.excluded) }
        back.forceActiveFocus()
    }
    function copyList(list) {
        return list ? { wifi: list.wifi, mobile: list.mobile, ethernet: list.ethernet,
                        names: Array.from(list.names), patterns: Array.from(list.patterns || []) }
                    : { wifi: false, mobile: false, ethernet: false, names: [], patterns: [] }
    }
    function update(key, value) {
        const next = Object.assign({}, draft)
        next[key] = value
        draft = next
        error = ""
    }
    function setRule(key, value) {
        const next = copyList(selected)
        next[key] = value
        update(draft.through ? "included" : "excluded", next)
    }
    function hasWildcard(name) { return name.indexOf("*") >= 0 || name.indexOf("?") >= 0 }
    function add(name, typed) {
        if (!backend.validWifiName(name)) {
            error = qsTr("Enter a Wi-Fi name up to 32 bytes.")
            return false
        }
        const key = typed && hasWildcard(name) ? "patterns" : "names"
        if (selected[key].indexOf(name) < 0)
            setRule(key, selected[key].concat([name]))
        error = ""
        return true
    }
    function submitName() {
        if (!add(field.text, true)) return false
        field.text = ""
        return true
    }
    function save() {
        if (reading || (draft.active && field.text.length && !submitName())) return
        if (draft.active && backend.activeIndex < 0) {
            error = qsTr("Select a config first")
            return
        }
        if (backend.saveNetworks(draft)) shell.overlay = ""
        else error = qsTr("Enter a Wi-Fi name up to 32 bytes.")
    }
    Connections {
        target: dialog.backend
        function onCurrentWifiReady(name) {
            if (!dialog.reading) return
            dialog.reading = false
            if (name.length) dialog.add(name, false)
            else dialog.error = qsTr("Wi-Fi name unavailable. Check location access or enter it manually.")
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
    component SwitchRow: RowLayout {
        id: row
        required property string label
        required property string key
        readonly property bool checked: key === "active" ? !!dialog.draft.active
            : !!(dialog.selected && dialog.selected[key])
        function change() {
            if (key === "active") dialog.update("active", !checked)
            else if (key !== "wifi" || !field.text.length || dialog.submitName()) dialog.setRule(key, !checked)
        }
        Layout.fillWidth: true; Layout.preferredHeight: 34
        Text {
            Layout.fillWidth: true; elide: Text.ElideRight
            text: row.label; color: dialog.theme.text; font.pixelSize: 14
        }
        Toggle {
            objectName: "network-" + row.key
            accent: dialog.theme.accent; offColor: dialog.theme.toggleOff
            checked: row.checked; onToggled: row.change()
            activeFocusOnTab: true
            Accessible.role: Accessible.CheckBox
            Accessible.name: row.label; Accessible.checked: checked
            Accessible.onPressAction: row.change()
            Keys.onSpacePressed: row.change()
        }
    }

    Rectangle {
        id: card
        objectName: "networkCard"
        width: Math.min(parent.width - 28, 372)
        height: Math.min(parent.height - dialog.shell.titlebarSafeTop - 12, form.implicitHeight + 118)
        x: (parent.width - width) / 2
        y: Math.max(dialog.shell.titlebarSafeTop, (parent.height - height) / 2)
        radius: 14; color: theme.bg; border.color: theme.border
        PopupShadow { radius: card.radius; strength: theme.dark ? 0.5 : 0.2 }
        MouseArea { anchors.fill: parent; onClicked: card.forceActiveFocus() }
        RowLayout {
            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
            anchors.margins: 16; height: 24; spacing: 12
            Text {
                id: back
                objectName: "networkBack"
                text: "←"; font.pixelSize: 20; activeFocusOnTab: true
                color: backMouse.containsMouse || activeFocus ? theme.text : theme.textDim
                Accessible.role: Accessible.Button; Accessible.name: qsTr("Back")
                Accessible.onPressAction: dialog.shell.overlay = ""
                Keys.onSpacePressed: dialog.shell.overlay = ""
                Keys.onReturnPressed: dialog.shell.overlay = ""
                MouseArea { id: backMouse; anchors.fill: parent; anchors.margins: -6; hoverEnabled: true
                            onClicked: dialog.shell.overlay = "" }
            }
            Text {
                Layout.fillWidth: true; elide: Text.ElideRight
                text: qsTr("Auto-connect"); font.pixelSize: 16; font.weight: Font.Medium; color: theme.text
            }
        }
        Flickable {
            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: buttons.top
            anchors.leftMargin: 16; anchors.rightMargin: 16; anchors.topMargin: 54; anchors.bottomMargin: 14
            contentWidth: width; contentHeight: form.implicitHeight; clip: true
            ColumnLayout {
                id: form; width: parent.width; spacing: 4; enabled: !dialog.reading
                SwitchRow { label: qsTr("Enable auto-connect"); key: "active" }
                ColumnLayout {
                    visible: !!dialog.draft.active
                    Layout.fillWidth: true; spacing: 4
                    Dropdown {
                        objectName: "networkMode"; shell: dialog.shell; theme: dialog.theme
                        label: qsTr("Mode"); value: dialog.draft.through ? "through" : "bypass"
                        model: [{v:"bypass",t:qsTr("Bypass VPN")},{v:"through",t:qsTr("Through VPN")}]
                        onPicked: function(v) {
                            if (!field.text.length || dialog.submitName()) dialog.update("through", v === "through")
                        }
                    }
                    Text {
                        Layout.fillWidth: true; Layout.bottomMargin: 4
                        color: theme.textDim; font.pixelSize: 12; wrapMode: Text.Wrap
                        text: dialog.draft.through
                            ? qsTr("VPN connects only on selected networks and disconnects everywhere else.")
                            : qsTr("VPN disconnects on selected networks and connects everywhere else.")
                    }
                    SwitchRow { label: qsTr("All Wi-Fi networks"); key: "wifi" }
                    SwitchRow { label: qsTr("Mobile data"); key: "mobile" }
                    SwitchRow { label: qsTr("Ethernet"); key: "ethernet" }
                    Dropdown {
                        objectName: "networkDelay"; shell: dialog.shell; theme: dialog.theme
                        label: qsTr("Disconnect on Wi-Fi"); value: String(dialog.draft.delaySeconds)
                        model: [{v:"0", t:qsTr("Immediately")},
                                {v:"5", t:qsTr("After %1 s").arg(5)},
                                {v:"10", t:qsTr("After %1 s").arg(10)},
                                {v:"30", t:qsTr("After %1 s").arg(30)},
                                {v:"60", t:qsTr("After %1 min").arg(1)},
                                {v:"300", t:qsTr("After %1 min").arg(5)}]
                        onPicked: function(v) { dialog.update("delaySeconds", Number(v)) }
                    }
                    ColumnLayout {
                        id: names
                        visible: !!dialog.selected && !dialog.selected.wifi
                        Layout.fillWidth: true; Layout.topMargin: 8; spacing: 8
                        SectionLabel { text: qsTr("Wi-Fi networks"); theme: dialog.theme }
                        Text {
                            Layout.fillWidth: true; wrapMode: Text.Wrap; font.pixelSize: 12; color: theme.textDim
                            text: qsTr("Use Office-* to match all names starting with Office-. The * matches any number of characters, ? matches one.")
                        }
                        Flow {
                            Layout.fillWidth: true; spacing: 6; visible: chips.count > 0
                            Repeater {
                                id: chips; model: dialog.selected ? dialog.selected.names.concat(dialog.selected.patterns) : []
                                Rectangle {
                                    id: chip
                                    required property string modelData
                                    required property int index
                                    readonly property bool pattern: index >= dialog.selected.names.length
                                    radius: 13; color: theme.surface
                                    implicitWidth: nameText.width + 39; implicitHeight: 28
                                    Text {
                                        id: nameText; anchors.left: parent.left; anchors.leftMargin: 11
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: !chip.pattern && dialog.hasWildcard(chip.modelData)
                                              ? qsTr("%1 (exact)").arg(chip.modelData) : chip.modelData
                                        textFormat: Text.PlainText
                                        width: Math.min(implicitWidth, chip.parent ? chip.parent.width - 39 : 190)
                                        elide: Text.ElideRight; color: theme.text; font.pixelSize: 13
                                    }
                                    ChipX {
                                        theme: dialog.theme; anchors.left: nameText.right; anchors.leftMargin: 5
                                        anchors.verticalCenter: parent.verticalCenter
                                        onClicked: {
                                            const key = chip.pattern ? "patterns" : "names"
                                            dialog.setRule(key, dialog.selected[key].filter(name => name !== chip.modelData))
                                        }
                                    }
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true; spacing: 8
                            Field {
                                id: field; objectName: "networkName"
                                Layout.fillWidth: true; Layout.minimumWidth: 0; spacing: 0
                                placeholder: qsTr("Wi-Fi network name")
                                textColor: theme.text; fieldBg: theme.inputBg; fieldBorder: theme.inputBorder
                                fieldFocus: theme.accent; placeholderColor: theme.textFaint
                                Connections { target: field.input; function onAccepted() { dialog.submitName() } }
                            }
                            DialogButton {
                                theme: dialog.theme; implicitWidth: 34; text: "+"; Accessible.name: qsTr("Add Wi-Fi by name")
                                enabled: field.text.length > 0; onClicked: dialog.submitName()
                            }
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true; visible: text.length > 0; text: dialog.error
                    color: theme.danger; font.pixelSize: 12; wrapMode: Text.Wrap
                }
            }
        }
        RowLayout {
            id: buttons
            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
            anchors.margins: 16; spacing: 10
            DialogButton {
                objectName: "networkCurrent"; theme: dialog.theme; text: qsTr("Add current network")
                visible: names.visible; enabled: !dialog.reading
                onClicked: { dialog.reading = true; dialog.backend.requestCurrentWifi() }
            }
            Item { Layout.fillWidth: true }
            DialogButton {
                objectName: "networkSave"; theme: dialog.theme; text: qsTr("Save")
                primary: true; enabled: !dialog.reading; onClicked: dialog.save()
            }
        }
    }
}
