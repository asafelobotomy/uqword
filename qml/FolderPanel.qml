import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// Find in folder: every line with the words, in the text files of the folder the open document
// is in (and the folders inside it), or of the notes folder. A click opens the file at the line.
Rectangle {
    id: panel
    /// The open document's file ("" when it has none yet): its folder is the one searched.
    property string docPath: ""
    property bool inNotes: false
    readonly property string folder: inNotes || docPath === "" ? App.notesFolder : App.folderOf(docPath)
    signal openAt(string path, int line, int column)
    color: Theme.surface

    function open(text) {
        if (text && text.indexOf("\n") < 0)
            field.text = text;
        field.forceActiveFocus();
        field.selectAll();
        run();
    }
    function run() { finder.search(folder, field.text, matchCase.checked); }
    onFolderChanged: if (visible) run()

    FolderFind { id: finder }
    Timer {
        id: soon
        interval: 250
        onTriggered: panel.run()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Label {
            Layout.fillWidth: true
            text: qsTr("Find in folder")
            font.pointSize: Theme.bodySize + 3
            font.weight: Font.DemiBold
            color: Theme.text
        }
        TextField {
            id: field
            Layout.fillWidth: true
            placeholderText: qsTr("Words to find")
            Accessible.name: placeholderText
            selectByMouse: true
            onTextEdited: soon.restart()
            Keys.onReturnPressed: {
                if (finder.results.length > 0 && !finder.busy)
                    panel.openAt(finder.results[0].path, finder.results[0].line, finder.results[0].column);
                else
                    panel.run();
            }
            Keys.onDownPressed: list.forceActiveFocus()
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            PillButton {
                text: qsTr("This folder")
                enabled: panel.docPath !== ""
                primary: !panel.inNotes && panel.docPath !== ""
                onClicked: panel.inNotes = false
            }
            PillButton {
                text: qsTr("Notes")
                primary: panel.inNotes || panel.docPath === ""
                onClicked: panel.inNotes = true
            }
            Item { Layout.fillWidth: true }
            PillButton {
                id: matchCase
                checkable: true
                text: "Aa"
                primary: checked
                Accessible.name: qsTr("Match capitals")
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Match capitals")
                onClicked: panel.run()
            }
        }
        Label {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            color: Theme.textMuted
            font.pointSize: Theme.smallSize
            wrapMode: Text.Wrap
            text: field.text === "" ? qsTr("Type the words to look for.")
                : finder.busy ? qsTr("Looking…")
                : finder.results.length === 0 ? qsTr("Nothing found in %n file(s).", "", finder.files)
                : finder.more ? qsTr("The first %1 places; there are more.").arg(finder.results.length)
                : qsTr("%n place(s)", "", finder.results.length)
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: finder.results
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: UqScrollBar {}
            keyNavigationEnabled: true
            Keys.onReturnPressed: if (currentItem) currentItem.clicked()

            delegate: ItemDelegate {
                id: row
                required property var modelData
                required property int index
                width: list.width - list.ScrollBar.vertical.room
                hoverEnabled: true
                padding: 6
                topPadding: modelData.first ? 10 : 4
                onClicked: panel.openAt(modelData.path, modelData.line, modelData.column)
                background: UqPick {
                    hovered: row.hovered
                    focused: row.visualFocus || (list.activeFocus && list.currentIndex === row.index)
                }
                contentItem: ColumnLayout {
                    spacing: 2
                    Label {
                        Layout.fillWidth: true
                        visible: row.modelData.first
                        textFormat: Text.PlainText
                        text: row.modelData.name
                        elide: Text.ElideMiddle
                        color: Theme.text
                        font.weight: Font.DemiBold
                    }
                    RowLayout {
                        spacing: 8
                        Label {
                            textFormat: Text.PlainText
                            text: row.modelData.line
                            color: Theme.textMuted
                            font.family: Theme.editorFont
                            font.pointSize: Theme.smallSize
                            horizontalAlignment: Text.AlignRight
                            Layout.preferredWidth: 30
                        }
                        Label {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: row.modelData.text
                            elide: Text.ElideRight
                            color: Theme.text
                            font.family: Theme.editorFont
                            font.pointSize: Theme.smallSize
                        }
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: panel.folder
            elide: Text.ElideMiddle
            color: Theme.textMuted
            font.pointSize: Theme.smallSize
        }
    }
}
