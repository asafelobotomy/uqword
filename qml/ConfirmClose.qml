import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// "Save changes?" before closing documents with unsaved edits: Save (each in turn; a new
// document asks where), Don't save, or Cancel.
Dialog {
    id: dlg
    property ListModel docs
    property var actions
    property var indexes: []
    property var onDone: null

    function ask(list, done) {
        indexes = list;
        onDone = done;
        open();
    }

    anchors.centerIn: Overlay.overlay
    modal: true
    width: Math.min(460, Overlay.overlay ? Overlay.overlay.width - 40 : 460)
    padding: 20
    title: indexes.length === 1 ? qsTr("Save changes to %1?").arg(docs.count > indexes[0] ? docs.get(indexes[0]).name : "")
                                : qsTr("Save changes to %1 documents?").arg(indexes.length)
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    header: Label {
        textFormat: Text.PlainText
        text: dlg.title
        padding: 20
        bottomPadding: 0
        font.pointSize: Theme.bodySize + 2
        font.weight: Font.DemiBold
        color: Theme.text
        wrapMode: Text.Wrap
    }

    contentItem: ColumnLayout {
        spacing: 14
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.textMuted
            textFormat: Text.PlainText
            text: {
                const n = [];
                for (const i of dlg.indexes)
                    if (i < dlg.docs.count)
                        n.push(dlg.docs.get(i).name);
                return (dlg.indexes.length > 1 ? n.join(", ") + "\n\n" : "") + qsTr("Your changes are lost if you don't save them.") + "\n" + qsTr("Keys: S save, D don't save, Esc cancel.");
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            PillButton {
                text: qsTr("Don't save")
                onClicked: { dlg.close(); if (dlg.onDone) dlg.onDone(); }
            }
            Item { Layout.fillWidth: true }
            PillButton {
                text: qsTr("Cancel")
                onClicked: dlg.close()
            }
            PillButton {
                primary: true
                text: qsTr("Save")
                onClicked: { dlg.close(); dlg.saveFrom(0); }
            }
        }
    }

    // Keys for the three answers, like KWrite's and Notepad++'s dialogs.
    Shortcut { sequences: ["S", "Return"]; enabled: dlg.opened; onActivated: { dlg.close(); dlg.saveFrom(0); } }
    Shortcut { sequences: ["D", "N"]; enabled: dlg.opened; onActivated: { dlg.close(); if (dlg.onDone) dlg.onDone(); } }

    // One after another, so a Save As dialog finishes before the next.
    function saveFrom(k) {
        if (k >= indexes.length) {
            if (onDone) onDone();
            return;
        }
        actions.save(indexes[k], ok => { if (ok) saveFrom(k + 1); });
    }
}
