import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword
import "logic.js" as Logic

// Notes: the Markdown files in the notes folder (~/Documents/Notes), newest first, searched by
// their words. A new note gets a file named after its title; it saves like any document.
Rectangle {
    id: panel
    signal openNote(string path)
    signal newNote(string title)

    property var items: []
    color: Theme.surface

    function refresh() { items = App.notes(search.text); }
    onVisibleChanged: if (visible) refresh()

    Timer {
        id: searchSoon
        interval: 180
        onTriggered: panel.refresh()
    }
    Connections {
        target: App
        // A save adds to the recent list: the note's title or time may have changed.
        function onRecentChanged() { if (panel.visible) panel.refresh(); }
        function onSettingsChanged() { if (panel.visible) panel.refresh(); }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: qsTr("Notes")
                font.pointSize: Theme.bodySize + 3
                font.weight: Font.DemiBold
                color: Theme.text
            }
            IconButton {
                iconName: "plus"
                tip: qsTr("New note")
                size: 32
                onClicked: panel.newNote(search.text.trim())
            }
        }

        TextField {
            id: search
            Layout.fillWidth: true
            placeholderText: qsTr("Search notes")
            Accessible.name: placeholderText
            selectByMouse: true
            onTextEdited: searchSoon.restart()
            Keys.onReturnPressed: {
                if (panel.items.length > 0)
                    panel.openNote(panel.items[0].path);
                else if (text.trim() !== "")
                    panel.newNote(text.trim());
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 2
            model: panel.items
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: UqScrollBar {}
            readonly property real now: Date.now()

            delegate: ItemDelegate {
                id: row
                required property var modelData
                width: list.width - list.ScrollBar.vertical.room
                hoverEnabled: true
                padding: 8
                onClicked: panel.openNote(modelData.path)
                ToolTip.visible: hovered
                ToolTip.delay: 900
                // "<" + U+2060: this control would take text that looks like HTML as HTML.
                ToolTip.text: modelData.path.replace(/</g, "<\u2060")
                background: UqPick {
                    hovered: row.hovered
                    focused: row.visualFocus
                }
                contentItem: ColumnLayout {
                    spacing: 2
                    RowLayout {
                        Label {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: row.modelData.title
                            elide: Text.ElideRight
                            color: Theme.text
                            font.weight: Font.DemiBold
                        }
                        Label {
                            textFormat: Text.PlainText
                            text: Logic.ago(row.modelData.modified, list.now)
                            color: Theme.textMuted
                            font.pointSize: Theme.smallSize
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text !== ""
                        textFormat: Text.PlainText
                        text: row.modelData.snippet
                        color: Theme.textMuted
                        font.pointSize: Theme.smallSize
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                width: list.width - 20
                visible: list.count === 0
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: Theme.textMuted
                textFormat: Text.PlainText
                text: search.text ? qsTr("No notes with “%1”. Press Enter to start one.").arg(search.text)
                                  : qsTr("No notes yet. Notes are Markdown files in %1.").arg(App.notesFolder)
            }
        }

        Label {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: App.notesFolder
            elide: Text.ElideMiddle
            color: Theme.textMuted
            font.pointSize: Theme.smallSize
        }
    }
}
