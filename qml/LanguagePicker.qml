import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// Ctrl+Shift+L or the language in the status bar: every language uQword highlights, searched by
// name, plus plain text.
Popup {
    id: pop
    signal picked(string name)
    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: 60
    width: 360
    height: Math.min(480, parent.height - 100)
    modal: true
    padding: 10
    onOpened: { field.text = ""; field.forceActiveFocus(); list.currentIndex = 0; }
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    readonly property var all: [{ name: "", label: qsTr("Plain text"), section: "" }].concat(App.languages)
    readonly property var shown: {
        const q = field.text.trim().toLowerCase();
        return q === "" ? all : all.filter(l => l.label.toLowerCase().indexOf(q) >= 0
                                               || l.name.toLowerCase().indexOf(q) >= 0);
    }
    function choose(i) {
        if (i < 0 || i >= shown.length)
            return;
        picked(shown[i].name);
        close();
    }
    contentItem: ColumnLayout {
        spacing: 8
        TextField {
            id: field
            Layout.fillWidth: true
            placeholderText: qsTr("Language")
            Accessible.name: placeholderText
            onTextEdited: list.currentIndex = 0
            Keys.onDownPressed: list.incrementCurrentIndex()
            Keys.onUpPressed: list.decrementCurrentIndex()
            onAccepted: pop.choose(list.currentIndex)
        }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: pop.shown
            highlightMoveDuration: 0
            ScrollBar.vertical: UqScrollBar {}
            delegate: ItemDelegate {
                id: row
                required property var modelData
                required property int index
                width: list.width - list.ScrollBar.vertical.room
                highlighted: ListView.isCurrentItem
                onClicked: pop.choose(index)
                background: UqPick {
                    id: pick
                    radius: Theme.radiusInner
                    selected: row.highlighted
                    hovered: row.hovered
                }
                contentItem: RowLayout {
                    Label { Layout.fillWidth: true; textFormat: Text.PlainText; text: row.modelData.label; color: pick.ink; elide: Text.ElideRight }
                    Label { textFormat: Text.PlainText; text: row.modelData.section; color: pick.inkMuted; font.pointSize: Theme.smallSize }
                }
            }
        }
    }
}
