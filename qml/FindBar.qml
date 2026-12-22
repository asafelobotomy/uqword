import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// Find (Ctrl+F) and replace (Ctrl+H) at the bottom of the window: as you type it jumps to the
// next match and counts them; case, whole word and regular expressions are toggles.
Rectangle {
    id: bar
    property var editor
    property bool replacing: false
    property int matchIndex: 0
    property int matchCount: 0
    readonly property var opts: ({ caseSensitive: caseBtn.checked, wholeWord: wordBtn.checked, regex: regexBtn.checked })
    readonly property string problem: editor && query.text ? editor.helper.queryError(query.text, opts) : ""

    visible: false
    implicitHeight: col.implicitHeight + 12
    color: Theme.surface

    function open(replace, selected) {
        replacing = replace;
        visible = true;
        if (selected && selected.indexOf("\n") < 0)
            query.text = selected;
        query.forceActiveFocus();
        query.selectAll();
        recount();
    }
    function hide() {
        visible = false;
        if (editor)
            editor.focusText();
    }
    function recount() {
        if (!editor || !query.text || problem) {
            matchCount = 0;
            matchIndex = 0;
            return;
        }
        const a = editor.area;
        const r = editor.helper.findNext(query.text, opts, Math.min(a.selectionStart, a.selectionEnd), false);
        matchCount = r.count || 0;
        matchIndex = r.start >= 0 && r.start === Math.min(a.selectionStart, a.selectionEnd) ? r.index : 0;
    }
    /// Selects the next (or previous) match after the selection.
    function step(backward) {
        if (!editor || !query.text)
            return open(false, editor ? editor.area.selectedText : "");
        const a = editor.area;
        const from = backward ? Math.min(a.selectionStart, a.selectionEnd) : Math.max(a.selectionStart, a.selectionEnd);
        const r = editor.helper.findNext(query.text, opts, from, backward);
        matchCount = r.count || 0;
        if (r.start < 0) {
            matchIndex = 0;
            return;
        }
        a.select(r.start, r.end);
        matchIndex = r.index;
    }
    function searchFromCursor() {
        if (!editor || !query.text || problem)
            return recount();
        const a = editor.area;
        const r = editor.helper.findNext(query.text, opts, Math.min(a.selectionStart, a.selectionEnd), false);
        matchCount = r.count || 0;
        matchIndex = r.start >= 0 ? r.index : 0;
        if (r.start >= 0)
            a.select(r.start, r.end);
    }
    function replaceOne() {
        if (!editor || editor.readOnly)
            return;
        const a = editor.area;
        const next = editor.helper.replaceOne(query.text, replacement.text, opts, a.selectionStart, a.selectionEnd);
        if (next >= 0)
            a.cursorPosition = next;
        step(false);
    }
    function replaceAll() {
        if (!editor || editor.readOnly)
            return;
        const n = editor.helper.replaceAll(query.text, replacement.text, opts);
        Window.window.say(n === 1 ? qsTr("Replaced 1 match") : qsTr("Replaced %1 matches").arg(n));
        recount();
    }

    onOptsChanged: if (visible) searchFromCursor()
    onEditorChanged: if (visible) recount()

    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: 1
        color: Theme.border
        opacity: 0.6
    }

    ColumnLayout {
        id: col
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter }
        anchors.leftMargin: 10
        anchors.rightMargin: 6
        spacing: 6

        RowLayout {
            spacing: 4
            TextField {
                id: query
                Layout.fillWidth: true
                Layout.maximumWidth: 420
                placeholderText: qsTr("Find")
                Accessible.name: placeholderText
                color: bar.problem ? Theme.error : Theme.text
                selectByMouse: true
                onTextEdited: bar.searchFromCursor()
                Keys.onReturnPressed: event => bar.step(event.modifiers & Qt.ShiftModifier)
                Keys.onEscapePressed: bar.hide()
            }
            IconButton { id: caseBtn; iconName: "case"; tip: qsTr("Match case"); size: 30; checkable: true; active: checked }
            IconButton { id: wordBtn; iconName: "word"; tip: qsTr("Whole words"); size: 30; checkable: true; active: checked }
            IconButton { id: regexBtn; iconName: "regex"; tip: qsTr("Regular expression"); size: 30; checkable: true; active: checked }
            Label {
                Layout.minimumWidth: 90
                horizontalAlignment: Text.AlignHCenter
                color: bar.problem || (query.text && bar.matchCount === 0) ? Theme.error : Theme.textMuted
                textFormat: Text.PlainText
                text: bar.problem ? qsTr("Not valid")
                      : !query.text ? "" : bar.matchCount === 0 ? qsTr("No matches")
                      : bar.matchIndex > 0 ? qsTr("%1 of %2").arg(bar.matchIndex).arg(bar.matchCount)
                      : (bar.matchCount === 1 ? qsTr("1 match") : qsTr("%1 matches").arg(bar.matchCount))
                ToolTip.visible: bar.problem !== "" && hover.hovered
                // "<" + U+2060: this control would take text that looks like HTML as HTML.
                ToolTip.text: (bar.problem || "").replace(/</g, "<\u2060")
                HoverHandler { id: hover }
            }
            IconButton { iconName: "chevron-up"; tip: qsTr("Previous (Shift+F3)"); size: 30; onClicked: bar.step(true) }
            IconButton { iconName: "chevron-down"; tip: qsTr("Next (F3)"); size: 30; onClicked: bar.step(false) }
            IconButton {
                iconName: "replace"
                tip: qsTr("Replace (Ctrl+H)")
                size: 30
                active: bar.replacing
                onClicked: bar.replacing = !bar.replacing
            }
            Item { Layout.fillWidth: true }
            IconButton { iconName: "close"; tip: qsTr("Close (Esc)"); size: 30; onClicked: bar.hide() }
        }
        RowLayout {
            visible: bar.replacing
            spacing: 6
            TextField {
                id: replacement
                Layout.fillWidth: true
                Layout.maximumWidth: 420
                placeholderText: regexBtn.checked ? qsTr("Replace with (\\1 for a group)") : qsTr("Replace with")
                Accessible.name: placeholderText
                selectByMouse: true
                Keys.onReturnPressed: bar.replaceOne()
                Keys.onEscapePressed: bar.hide()
            }
            PillButton {
                text: qsTr("Replace")
                implicitHeight: 30
                enabled: bar.matchCount > 0 && bar.editor && !bar.editor.readOnly
                onClicked: bar.replaceOne()
            }
            PillButton {
                text: qsTr("Replace all")
                implicitHeight: 30
                enabled: bar.matchCount > 0 && bar.editor && !bar.editor.readOnly
                onClicked: bar.replaceAll()
            }
            Item { Layout.fillWidth: true }
        }
    }
}
