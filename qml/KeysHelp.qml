import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// The list of keyboard shortcuts (F1, or the menu). What it lists is checked against
// Shortcuts.qml by tests/gui/keys.test.mjs, so a new key can't be left out of it.
Dialog {
    id: dlg
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: Math.min(560, Overlay.overlay ? Overlay.overlay.width - 40 : 560)
    height: Math.min(640, Overlay.overlay ? Overlay.overlay.height - 40 : 640)
    padding: 0
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    header: RowLayout {
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            Layout.margins: 18
            text: qsTr("Keyboard shortcuts")
            font.pointSize: Theme.bodySize + 3
            font.weight: Font.DemiBold
            color: Theme.text
        }
        IconButton { Layout.rightMargin: 10; iconName: "close"; tip: qsTr("Close"); size: 32; onClicked: dlg.close() }
    }
    onOpened: view.forceActiveFocus()

    /// Each group: a title and rows of [keys, what they do]. Keys are separated by two spaces.
    readonly property var groups: [
        { title: qsTr("Files"), rows: [
            ["Ctrl+N", qsTr("New document")],
            ["Ctrl+O", qsTr("Open a file")],
            ["Ctrl+S", qsTr("Save")],
            ["Ctrl+Shift+S", qsTr("Save as")],
            ["Ctrl+Alt+S", qsTr("Save all")],
            ["Ctrl+P", qsTr("Print")],
            ["Ctrl+W  Ctrl+F4", qsTr("Close the tab")],
            ["Ctrl+Shift+T", qsTr("Reopen the tab closed last")],
            ["Ctrl+Q", qsTr("Quit")]] },
        { title: qsTr("Moving around"), rows: [
            ["Ctrl+Tab  Ctrl+PgDown", qsTr("Next tab")],
            ["Ctrl+Shift+Tab  Ctrl+PgUp", qsTr("Previous tab")],
            ["Ctrl+F", qsTr("Find")],
            ["Ctrl+H", qsTr("Find and replace")],
            ["Ctrl+Shift+F", qsTr("Find in the folder, or in the notes")],
            ["F3  Shift+F3", qsTr("Next and previous match")],
            ["Ctrl+G", qsTr("Go to a line")],
            ["Alt+G", qsTr("Go to a line, with nano keys")],
            ["F6", qsTr("Between the text and the buttons")],
            ["Ctrl+Shift+N", qsTr("Show or hide the notes")]] },
        { title: qsTr("Lines"), rows: [
            ["Ctrl+/", qsTr("Comment or uncomment")],
            ["Ctrl+D", qsTr("Duplicate")],
            ["Ctrl+Shift+K", qsTr("Delete")],
            ["Alt+Up  Alt+Down", qsTr("Move up or down")],
            ["F9", qsTr("Sort A to Z")],
            ["Ctrl+U  Ctrl+Shift+U", qsTr("UPPER CASE and lower case")]] },
        { title: qsTr("Notes and formatted documents"), rows: [
            ["Ctrl+B  Ctrl+I", qsTr("Bold and italic")],
            ["Ctrl+U", qsTr("Underline (formatted documents)")],
            ["Ctrl+K", qsTr("Link")],
            ["Ctrl+1  Ctrl+2  Ctrl+3", qsTr("Heading 1, 2 and 3")],
            ["Ctrl+Return", qsTr("Tick or untick a task")],
            ["Alt+Return", qsTr("Open the note a [[link]] names (or Ctrl+Click on it)")]] },
        { title: qsTr("Several cursors"), rows: [
            ["Alt+Click", qsTr("One more cursor where you click")],
            ["Ctrl+Alt+Down", qsTr("One more cursor on the line below")],
            ["Ctrl+Alt+Up", qsTr("One more cursor on the line above")],
            ["Ctrl+Shift+D", qsTr("Select the word, then the next place it stands")],
            ["Esc", qsTr("Back to one cursor")]] },
        { title: qsTr("Spelling"), rows: [
            ["F7", qsTr("Go to the next misspelt word")],
            ["Ctrl+.", qsTr("Other spellings for the word at the cursor")]] },
        { title: qsTr("Window"), rows: [
            ["Ctrl++  Ctrl+-  Ctrl+0", qsTr("Larger, smaller and normal text")],
            ["Ctrl+Shift+L", qsTr("Choose the language")],
            ["Ctrl+,", qsTr("Settings")],
            ["F1", qsTr("This list")]] }
    ]

    contentItem: UqScrollView {
        id: view
        clip: true
        contentWidth: availableWidth
        Keys.onUpPressed: ScrollBar.vertical.decrease()
        Keys.onDownPressed: ScrollBar.vertical.increase()
        ColumnLayout {
            width: parent.width
            spacing: 2
            Repeater {
                model: dlg.groups
                delegate: ColumnLayout {
                    id: group
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.leftMargin: 18
                    Layout.rightMargin: 18
                    spacing: 2
                    Label {
                        textFormat: Text.PlainText
                        Layout.topMargin: 12
                        Layout.bottomMargin: 4
                        text: group.modelData.title
                        color: Theme.accent
                        font.weight: Font.DemiBold
                    }
                    Repeater {
                        model: group.modelData.rows
                        delegate: RowLayout {
                            id: line
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 6
                            Accessible.role: Accessible.StaticText
                            Accessible.name: line.modelData[1] + ": " + line.modelData[0].replace(/  /g, ", ")
                            Label {
                                textFormat: Text.PlainText
                                Layout.fillWidth: true
                                text: line.modelData[1]
                                color: Theme.text
                                elide: Text.ElideRight
                            }
                            Repeater {
                                model: line.modelData[0].split("  ")
                                delegate: Rectangle {
                                    id: chip
                                    required property string modelData
                                    implicitWidth: key.implicitWidth + 14
                                    implicitHeight: key.implicitHeight + 6
                                    radius: 5
                                    color: Theme.surfaceAlt
                                    border.color: Theme.border
                                    Label {
                                        textFormat: Text.PlainText
                                        id: key
                                        anchors.centerIn: parent
                                        text: chip.modelData
                                        color: Theme.text
                                        font.family: Theme.fontMono
                                        font.pointSize: Theme.bodySize - 1
                                    }
                                }
                            }
                        }
                    }
                }
            }
            Item { implicitHeight: 14 }
        }
    }
}
