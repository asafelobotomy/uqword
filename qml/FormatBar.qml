import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword
import "markdown.js" as Md

// Formatting for Markdown documents: each button writes the Markdown for you (and takes it off
// again on a second press), so a note reads well as plain text and in the preview.
Rectangle {
    id: bar
    property var editor

    implicitHeight: 40
    color: Theme.bg

    function run(f) {
        if (!editor)
            return;
        const a = editor.area;
        editor.apply(f(a.text, a.selectionStart, a.selectionEnd, a.cursorPosition));
        a.forceActiveFocus();
    }

    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1
        color: Theme.border
        opacity: 0.4
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 2

        ComboBox {
            id: style
            Layout.preferredWidth: 140
            Layout.preferredHeight: 30
            model: [qsTr("Text"), qsTr("Heading 1"), qsTr("Heading 2"), qsTr("Heading 3")]
            currentIndex: bar.editor ? Math.min(3, Md.headingLevel(bar.editor.area.text, bar.editor.area.cursorPosition)) : 0
            focusPolicy: Qt.NoFocus
            onActivated: i => {
                const level = Md.headingLevel(bar.editor.area.text, bar.editor.area.cursorPosition);
                const mark = i === 0 ? "#".repeat(Math.max(1, level)) + " " : "#".repeat(i) + " ";
                bar.run((t, s, e) => Md.prefixLines(t, s, e, mark));
            }
        }
        Sep {}
        IconButton { iconName: "bold"; tip: qsTr("Bold (Ctrl+B)"); size: 32; onClicked: bar.run((t, s, e) => Md.wrap(t, s, e, "**")) }
        IconButton { iconName: "italic"; tip: qsTr("Italic (Ctrl+I)"); size: 32; onClicked: bar.run((t, s, e) => Md.wrap(t, s, e, "*")) }
        IconButton { iconName: "strike"; tip: qsTr("Strike through"); size: 32; onClicked: bar.run((t, s, e) => Md.wrap(t, s, e, "~~")) }
        IconButton { iconName: "code"; tip: qsTr("Code"); size: 32; onClicked: bar.run((t, s, e) => s !== e && t.slice(s, e).indexOf("\n") >= 0 ? Md.codeBlock(t, s, e) : Md.wrap(t, s, e, "`")) }
        Sep {}
        IconButton { iconName: "list"; tip: qsTr("Bulleted list"); size: 32; onClicked: bar.run((t, s, e) => Md.prefixLines(t, s, e, "- ")) }
        IconButton { iconName: "list-ordered"; tip: qsTr("Numbered list"); size: 32; onClicked: bar.run((t, s, e) => Md.prefixLines(t, s, e, "1. ")) }
        IconButton { iconName: "checklist"; tip: qsTr("Checklist (Ctrl+Enter ticks)"); size: 32; onClicked: bar.run((t, s, e) => Md.prefixLines(t, s, e, "- [ ] ")) }
        IconButton { iconName: "quote"; tip: qsTr("Quote"); size: 32; onClicked: bar.run((t, s, e) => Md.prefixLines(t, s, e, "> ")) }
        Sep {}
        IconButton { iconName: "link"; tip: qsTr("Link (Ctrl+K)"); size: 32; onClicked: bar.run(Md.link) }
        IconButton { iconName: "table"; tip: qsTr("Table"); size: 32; onClicked: bar.run((t, s, e, p) => Md.table(t, p)) }

        Item { Layout.fillWidth: true }

        IconButton {
            iconName: "preview"
            tip: qsTr("Show formatted beside the text")
            size: 32
            visible: App.settings.markdown_preview === true
            active: bar.editor !== null && bar.editor.previewWanted
            onClicked: bar.editor.previewWanted = !bar.editor.previewWanted
        }
    }

    component Sep: Rectangle {
        Layout.preferredWidth: 1
        Layout.preferredHeight: 20
        Layout.leftMargin: 4
        Layout.rightMargin: 4
        color: Theme.border
    }
}
