import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// What the window shows with nothing open: start something new, open a file, or pick up a
// recent one.
Item {
    id: start
    signal newDocument()
    signal openFile()
    signal openRecent(string path)
    signal showNotes()

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(520, start.width - 48)
        spacing: 16

        Image {
            Layout.alignment: Qt.AlignHCenter
            source: "qrc:/qt/qml/Uqword/icons/uqword.svg"
            sourceSize: Qt.size(72, 72)
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            text: "uQword"
            font.pointSize: Theme.headingSize + 4
            font.weight: Font.DemiBold
            color: Theme.text
        }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("Notes, code and writing: plain text, highlighted code, and Markdown with a live preview.")
            color: Theme.textMuted
        }
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8
            PillButton { primary: true; iconName: "new"; text: qsTr("New document"); onClicked: start.newDocument() }
            PillButton { iconName: "open"; text: qsTr("Open…"); onClicked: start.openFile() }
            PillButton { iconName: "notes"; text: qsTr("Notes"); onClicked: start.showNotes() }
        }

        Label {
            visible: App.recent.length > 0
            Layout.topMargin: 12
            text: qsTr("Recent")
            color: Theme.textMuted
            font.weight: Font.DemiBold
        }
        Repeater {
            model: App.recent.slice(0, 8)
            delegate: ItemDelegate {
                id: row
                required property string modelData
                Layout.fillWidth: true
                hoverEnabled: true
                onClicked: start.openRecent(modelData)
                background: UqPick {
                    hovered: row.hovered
                    focused: row.visualFocus
                }
                contentItem: RowLayout {
                    Label {
                        textFormat: Text.PlainText
                        text: row.modelData.split("/").pop()
                        color: Theme.text
                    }
                    Label {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: row.modelData.replace(App.homeFolder(), "~")
                        elide: Text.ElideMiddle
                        color: Theme.textMuted
                        font.pointSize: Theme.smallSize
                        horizontalAlignment: Text.AlignRight
                    }
                }
            }
        }
    }
}
