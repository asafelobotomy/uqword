import QtQuick
import Uqword
import "logic.js" as Logic
import "markdown.js" as Md

// The keys an editor handles itself: Tab and Shift+Tab on lines, Enter with the indent (and
// Markdown lists), closing brackets and quotes, and Backspace through an empty pair.
QtObject {
    id: keys
    property Item view

    function handle(event) {
        const v = view, a = v.area;
        if (a.readOnly)
            return;
        const mods = event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier);
        const s = a.selectionStart, e = a.selectionEnd, pos = a.cursorPosition;
        if (event.key === Qt.Key_Backtab || (event.key === Qt.Key_Tab && (event.modifiers & Qt.ShiftModifier))) {
            event.accepted = v.apply(Logic.indentLines(a.text, s, e, v.indentUnit, true));
            return;
        }
        if (event.key === Qt.Key_Tab && !mods) {
            if (s !== e && a.text.slice(s, e).indexOf("\n") >= 0)
                event.accepted = v.apply(Logic.indentLines(a.text, s, e, v.indentUnit, false));
            else
                event.accepted = v.apply({ start: s, end: e, text: v.indentUnit,
                                           selStart: s + v.indentUnit.length, selEnd: s + v.indentUnit.length });
            return;
        }
        if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && !mods
                && !(event.modifiers & Qt.ShiftModifier) && s === e) {
            event.accepted = v.apply(Logic.newline(a.text, pos, App.settings.auto_indent === true,
                                                   v.indentUnit, v.isMarkdown));
            return;
        }
        if (event.key === Qt.Key_Backspace && !mods && s === e && App.settings.auto_pairs === true
                && Logic.deletesPair(a.text, pos)) {
            event.accepted = v.apply({ start: pos - 1, end: pos + 1, text: "", selStart: pos - 1, selEnd: pos - 1 });
            return;
        }
        if (mods || event.text.length !== 1 || App.settings.auto_pairs !== true)
            return;
        if (s === e && Logic.skipsClose(a.text, pos, event.text)) {
            a.cursorPosition = pos + 1;
            event.accepted = true;
            return;
        }
        event.accepted = v.apply(Logic.autoPair(a.text, s, e, event.text));
    }
}
