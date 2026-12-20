import QtQuick
import QtQuick.Layouts
// QtQuick.Dialogs, not Qt.labs.platform. The labs one shows a NATIVE dialog or
// nothing: where the desktop provides no helper it falls back to Qt Widgets,
// which this application does not link — it is a QGuiApplication — and the only
// sign is a line on stderr nobody sees. Reported as "no file manager opens at
// all" on Linux. This one draws its own when there is no native dialog to show.
import QtQuick.Dialogs as Dialogs
import "components"

// Pick a program from the ones the system already knows about, so nobody has to
// go hunting through a file manager for a path they have never needed to know.
// The file dialog stays available for anything the list does not cover —
// portable programs, things installed outside the usual places.
Item {
    id: pickerRoot
    required property var shell
    required property var backend
    required property var theme

    // Below the window's own buttons, wherever the window says they are.
    readonly property int safeTop: shell.titlebarSafeTop
    readonly property int cardWidth: Math.min(width - 28, 420)

    anchors.fill: parent

    // Takes hover as well as clicks: the page under the dim is out of reach, and
    // its tiles lit up under the pointer as if they were not.
    Rectangle { anchors.fill: parent; color: "#000000"; opacity: 0.45
        MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: pickerRoot.shell.overlay = "" } }
    // Not while the file dialog is up: where Qt draws it, this shortcut saw its
    // Escape too, and closing the picker destroyed the dialog mid-key — a crash.
    Shortcut { sequences: ["Escape"]
               enabled: !pickerRoot.shell.windowPopupOpen && !fileDlg.visible
               onActivated: pickerRoot.shell.overlay = "" }

    function focusNext(backwards) {
        const stops = [searchField, appList, fileLink, pickerButtons.itemAt(0), pickerButtons.itemAt(1)]
        let current = -1
        for (let i = 0; i < stops.length; ++i)
            if (stops[i].activeFocus) current = i
        stops[(current + (backwards ? stops.length - 1 : 1)) % stops.length].forceActiveFocus()
    }
    Shortcut { sequence: "Tab"; enabled: !pickerRoot.shell.windowPopupOpen && !fileDlg.visible
               onActivated: pickerRoot.focusNext(false) }
    Shortcut { sequence: "Shift+Tab"; enabled: !pickerRoot.shell.windowPopupOpen && !fileDlg.visible
               onActivated: pickerRoot.focusNext(true) }

    // The scan touches the filesystem, so it happens once rather than on every
    // keystroke in the search field, and on a worker: done here, the first open
    // froze the window, on Windows for as long as every Start Menu shortcut took
    // to resolve. Until it is in the card says so, and whatever was typed
    // meanwhile is applied to the list when it arrives.
    property var allApps: []
    property var chosenFiles: []
    property var selected: []
    property string targetProfile: ""
    property string targetMode: ""
    function pathKey(path) { return Qt.platform.os === "linux" ? path : path.toLowerCase() }
    function selectedIndex(path) {
        for (let i = 0; i < selected.length; ++i)
            if (pathKey(selected[i]) === pathKey(path)) return i
        return -1
    }
    function toggle(path) {
        const next = selected.slice()
        const index = selectedIndex(path)
        if (index < 0) next.push(path)
        else next.splice(index, 1)
        selected = next
    }
    function applySelection() {
        if (backend.setAppRules(targetProfile, targetMode, selected)) shell.overlay = ""
    }
    readonly property bool scanning: !backend.installedAppsReady
    function reload() {
        allApps = Array.from(backend.installedApplications()).concat(chosenFiles)
        applyFilter(searchField.text)
    }
    onScanningChanged: if (!scanning) reload()
    Component.onCompleted: {
        targetProfile = backend.activeProfile
        targetMode = backend.vpnMode
        selected = Array.from(backend.appRules)
        backend.refreshInstalledApps()
        reload()
        searchField.forceActiveFocus()
    }

    function applyFilter(text) {
        var q = text.trim().toLowerCase()
        if (q.length === 0) { appList.model = allApps; return }
        var out = []
        for (var i = 0; i < allApps.length; ++i) {
            var a = allApps[i]
            // Match the path as well as the name: someone who knows they want
            // the one in /opt can type that, and it is the only way to tell two
            // copies of one program apart.
            if (a.name.toLowerCase().indexOf(q) !== -1 || a.path.toLowerCase().indexOf(q) !== -1)
                out.push(a)
        }
        appList.model = out
    }

    Rectangle {
        id: card
        x: (parent.width - width) / 2
        y: Math.max(pickerRoot.safeTop, (parent.height - height) / 2)
        width: pickerRoot.cardWidth
        height: Math.min(parent.height - pickerRoot.safeTop - 12, 460)
        radius: 14; color: theme.bg; border.color: theme.border; border.width: 1
        // Swallows clicks that land on the card's own margins and the gaps
        // between its children. Without it they reach the backdrop behind and
        // close the picker — mid-search, losing what was typed. The config
        // overlay has the same handler for the same reason.
        TapHandler { onTapped: card.forceActiveFocus() }

        ColumnLayout {
            anchors.fill: parent; anchors.margins: 14; spacing: 10

            // Back arrow before the title, the same as the config editor: this
            // is a step into a list and out again, not a dialog to be dismissed.
            RowLayout {
                Layout.fillWidth: true; spacing: 12
                Text { text: "←"; color: backMa.containsMouse ? theme.text : theme.textDim
                       font.pixelSize: 20
                    // An arrow cursor, as on every button; the hand is for links.
                    MouseArea { id: backMa; anchors.fill: parent; anchors.margins: -6
                        hoverEnabled: true
                        onClicked: pickerRoot.shell.overlay = "" } }
                Text { Layout.fillWidth: true; text: qsTr("Choose applications")
                       color: theme.text; font.pixelSize: 15; font.weight: Font.Medium }
            }

            Text {
                Layout.fillWidth: true
                visible: pickerRoot.targetMode === "selective"
                text: qsTr("Shared system DNS follows domain rules. To send a domain’s DNS queries through the VPN, add it to this mode’s rules.")
                wrapMode: Text.WordWrap
                color: theme.textDim
                font.pixelSize: 12
            }

            Rectangle {
                Layout.fillWidth: true; Layout.preferredHeight: 34; radius: 8
                color: theme.inputBg; border.width: 1
                border.color: searchField.activeFocus ? theme.accent : theme.inputBorder
                TextInput {
                    id: searchField
                    anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10
                    verticalAlignment: TextInput.AlignVCenter; clip: true
                    font.pixelSize: 13; color: theme.text
                    onTextChanged: pickerRoot.applyFilter(text)
                    Keys.onEscapePressed: pickerRoot.shell.overlay = ""
                    onAccepted: if (appList.model.length > 0) pickerRoot.toggle(appList.model[0].path)
                    Keys.onDownPressed: { appList.currentIndex = 0; appList.forceActiveFocus() }

                }
                Text { anchors.left: parent.left; anchors.leftMargin: 10
                       anchors.verticalCenter: parent.verticalCenter
                       text: qsTr("Search"); color: theme.textFaint; font.pixelSize: 13
                       visible: searchField.text.length === 0 }
            }

            ListView {
                id: appList
                Layout.fillWidth: true; Layout.fillHeight: true
                clip: true; spacing: 2
                model: []
                keyNavigationEnabled: true
                Keys.onSpacePressed: if (currentItem) pickerRoot.toggle(currentItem.modelData.path)
                Keys.onReturnPressed: if (currentItem) pickerRoot.toggle(currentItem.modelData.path)
                delegate: Rectangle {
                    required property var modelData
                    width: appList.width; height: 42; radius: 8
                    // Faded, like the rows of every other list, and from the card's
                    // own colour: from "transparent", which is black with no alpha,
                    // a fade would pass through grey.
                    color: rowMa.containsMouse || (ListView.isCurrentItem && appList.activeFocus) ? theme.surface : theme.bg
                    Accessible.role: Accessible.CheckBox
                    Accessible.name: modelData.name
                    Accessible.checkable: true
                    Accessible.checked: pickerRoot.selectedIndex(modelData.path) >= 0
                    Accessible.onToggleAction: pickerRoot.toggle(modelData.path)
                    Rectangle {
                        width: 18; height: 18; radius: 4
                        anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter
                        color: pickerRoot.selectedIndex(modelData.path) >= 0 ? theme.accent : theme.inputBg
                        border.width: 1; border.color: theme.inputBorder
                        Text { anchors.centerIn: parent; text: "✓"; color: theme.accentText; font.pixelSize: 13
                               visible: pickerRoot.selectedIndex(modelData.path) >= 0 }
                    }
                    Behavior on color { ColorAnimation { duration: 120 } }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left; anchors.leftMargin: 38
                        anchors.right: parent.right; anchors.rightMargin: 10
                        spacing: 1
                        Text { text: modelData.name; color: theme.text; font.pixelSize: 13
                               width: parent.width; elide: Text.ElideRight }
                        // The path is shown here and nowhere else: this is the
                        // moment someone needs it, to tell two copies of one
                        // program apart before choosing.
                        Text { text: modelData.path; color: theme.textFaint; font.pixelSize: 11
                               width: parent.width; elide: Text.ElideLeft }
                    }
                    MouseArea {
                        id: rowMa; anchors.fill: parent; hoverEnabled: true
                        onClicked: pickerRoot.toggle(modelData.path)
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                visible: appList.model.length === 0
                text: pickerRoot.scanning ? qsTr("Looking for installed applications…")
                      : pickerRoot.allApps.length === 0
                      ? qsTr("No installed applications were found. Choose a file instead.")
                      : qsTr("Nothing matches that.")
                color: theme.textFaint; font.pixelSize: 12; wrapMode: Text.WordWrap
            }

            Sep { Layout.fillWidth: true; theme: pickerRoot.theme }

            // No wider than its words, so it acts over them and not across the card.
            Text {
                id: fileLink
                objectName: "chooseFileLink"
                activeFocusOnTab: true
                Accessible.role: Accessible.Link
                Accessible.name: text
                Accessible.onPressAction: fileDlg.open()
                Keys.onReturnPressed: fileDlg.open()
                Keys.onSpacePressed: fileDlg.open()
                Layout.fillWidth: true; Layout.minimumWidth: 0; Layout.maximumWidth: Math.ceil(implicitWidth)
                elide: Text.ElideRight
                text: qsTr("Choose a file instead…"); font.pixelSize: 12
                color: browseMa.containsMouse ? theme.text : theme.accent
                font.underline: browseMa.containsMouse || activeFocus
                MouseArea { id: browseMa; anchors.fill: parent; anchors.margins: -4
                    hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: fileDlg.open() }
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Repeater {
                    id: pickerButtons
                    model: [qsTr("Cancel"), qsTr("Apply")]
                    delegate: Rectangle {
                        required property string modelData
                        required property int index
                        objectName: index === 0 ? "pickerCancel" : "pickerApply"
                        width: Math.max(76, buttonText.implicitWidth + 24); height: 32; radius: 8
                        color: index === 1 ? theme.accent : theme.surface
                        border.width: activeFocus ? 2 : 0; border.color: theme.text
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData
                        function activate() { if (index === 0) pickerRoot.shell.overlay = ""; else pickerRoot.applySelection() }
                        Accessible.onPressAction: activate()
                        Keys.onSpacePressed: activate()
                        Keys.onReturnPressed: activate()
                        Text { id: buttonText; anchors.centerIn: parent; text: modelData
                               color: index === 1 ? theme.accentText : theme.text; font.pixelSize: 13 }
                        MouseArea { anchors.fill: parent; onClicked: parent.activate() }
                    }
                }
            }
        }
    }

    Dialogs.FileDialog {
        id: fileDlg
        objectName: "appFileDialog"
        title: qsTr("Choose an application")
        nameFilters: Qt.platform.os === "windows"
                     ? [qsTr("Programs and shortcuts (*.exe *.lnk)"), qsTr("All files (*)")]
                     : [qsTr("Applications (*.desktop *.app)"), qsTr("All files (*)")]
        onAccepted: {
            const path = pickerRoot.backend.applicationRuleFromPath(fileDlg.selectedFile.toString())
            if (!path) return
            if (pickerRoot.selectedIndex(path) < 0) pickerRoot.toggle(path)
            const rows = pickerRoot.allApps.slice()
            if (!rows.some(function(a) { return pickerRoot.pathKey(a.path) === pickerRoot.pathKey(path) })) {
                const app = {name: path.split(/[\\/]/).pop(), path: path}
                rows.push(app)
                pickerRoot.chosenFiles = pickerRoot.chosenFiles.concat([app])
                pickerRoot.allApps = rows
            }
            searchField.text = ""
            pickerRoot.applyFilter("")
        }
    }
}
