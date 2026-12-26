import QtQuick
import Uqword

// Several cursors: Alt+click puts one more where you click, Ctrl+Alt+Down or Up one on the next
// line, Ctrl+Shift+D one on the next place the selected text stands. While there are more than
// one, typing, Backspace, Delete, paste and the arrow keys act at all of them; Esc or a plain
// click goes back to one. The others are kept and drawn by `more` (MoreCursors).
QtObject {
    id: keys
    property Item view
    property var more
    // Where the cursor was before it last moved: an Alt+click moves it, and the old place stays.
    property int was: 0
    property int now: 0
    signal said(string text)

    function moved() {
        was = now;
        now = view.area.cursorPosition;
    }
    /// A click in the text at `position`. The text area moves its cursor there (before or after
    /// this is told, by the Qt version): with Alt held, the place it leaves keeps a cursor.
    function clicked(position, alt) {
        if (!alt || view.rich)
            return more.clear();
        const old = view.area.cursorPosition === position ? was : view.area.cursorPosition;
        if (old !== position)
            more.toggleAt(old, position);
    }
    function next() {
        const a = view.area;
        const r = more.addNext(a.selectionStart, a.selectionEnd);
        if (r.start !== undefined && r.end > r.start)
            a.select(r.start, r.end);
        else if (r.none)
            keys.said(qsTr("“%1” stands nowhere else").arg(a.selectedText.length > 30 ? a.selectedText.slice(0, 30) + "…" : a.selectedText));
    }
    function line(direction) { more.addLine(view.area.cursorPosition, direction); }

    /// A key press while there are several cursors; true when it was dealt with here.
    function handle(event) {
        if (more.count === 0)
            return false;
        const a = view.area;
        const ctrl = (event.modifiers & Qt.ControlModifier) !== 0, alt = (event.modifiers & Qt.AltModifier) !== 0;
        const shift = (event.modifiers & Qt.ShiftModifier) !== 0;
        let text = event.text;
        switch (event.key) {
        case Qt.Key_Escape:
            more.clear();
            return true;
        case Qt.Key_Left: case Qt.Key_Right: case Qt.Key_Up: case Qt.Key_Down: case Qt.Key_Home: case Qt.Key_End:
            if (!alt)
                more.move(event.key, shift, ctrl);  // the text area moves its own
            return false;
        case Qt.Key_PageUp: case Qt.Key_PageDown:
            more.clear();
            return false;
        case Qt.Key_Backspace: case Qt.Key_Delete:
            if (ctrl || alt || a.readOnly)
                return false;
            a.cursorPosition = more.erase(a.selectionStart, a.selectionEnd, event.key === Qt.Key_Delete);
            return true;
        case Qt.Key_Return: case Qt.Key_Enter:
            text = "\n";
            break;
        case Qt.Key_Tab:
            text = view.indentUnit;
            break;
        }
        if (a.readOnly)
            return false;
        if (event.matches(StandardKey.Paste)) {
            a.cursorPosition = more.paste(a.selectionStart, a.selectionEnd);
            return true;
        }
        if (ctrl || alt || (event.modifiers & Qt.MetaModifier) || text.length === 0 || (text < " " && text !== "\n" && text !== "\t"))
            return false;   // copy, undo and the like act as they always do
        a.cursorPosition = more.type(a.selectionStart, a.selectionEnd, text);
        return true;
    }
}
