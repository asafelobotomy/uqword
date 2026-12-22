import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// Ctrl+G: a line number (or "line:column") to jump to.
Popup {
    id: pop
    property var editor
    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: 60
    width: 300
    modal: true
    padding: 14
    onOpened: { field.text = ""; field.forceActiveFocus(); }
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    function go() {
        const m = field.text.trim().match(/^(\d+)(?::(\d+))?$/);
        if (!m || !editor)
            return;
        editor.goToLine(Math.min(parseInt(m[1], 10), editor.helper.lineCount), m[2] ? parseInt(m[2], 10) - 1 : 0);
        close();
    }
    contentItem: ColumnLayout {
        spacing: 8
        Label {
            textFormat: Text.PlainText
            text: pop.editor ? qsTr("Go to line (1 to %1)").arg(pop.editor.helper.lineCount) : ""
            color: Theme.textMuted
        }
        TextField {
            id: field
            Layout.fillWidth: true
            placeholderText: qsTr("Line, or line:column")
            Accessible.name: placeholderText
            validator: RegularExpressionValidator { regularExpression: /\d{0,9}(:\d{0,6})?/ }
            onAccepted: pop.go()
        }
    }
}
