import QtQuick
import Uqword
import "vim.js" as Vim
import "nano.js" as Nano

// Vim and nano keys for one editor (setting `keys`: standard, vim or nano). Vim's modes and
// commands are worked out in vim.js; nano's cut buffer in nano.js. Window things (save, close,
// find...) go out as `command(name)`.
QtObject {
    id: mk
    property Item view
    readonly property string scheme: App.settings.keys || "standard"
    property var vim: Vim.initial()
    /// Where the cursor is in visual mode (the selection's moving end).
    property int vpos: 0
    property string cut: ""
    property bool lastWasCut: false
    property bool nanoHelp: true
    /// Normal and visual mode show a block cursor.
    readonly property bool block: scheme === "vim" && vim.mode !== "insert"
    readonly property string status: scheme === "vim" ? Vim.modeText(vim) : ""

    signal command(string name)

    onSchemeChanged: vim = Vim.initial()

    function name(event) {
        const ctrl = event.modifiers & Qt.ControlModifier, alt = event.modifiers & Qt.AltModifier;
        switch (event.key) {
        case Qt.Key_Escape: return "Esc";
        case Qt.Key_Return: case Qt.Key_Enter: return alt || ctrl ? "" : "Enter";
        case Qt.Key_Backspace: return "BS";
        case Qt.Key_Left: return "Left";
        case Qt.Key_Right: return "Right";
        case Qt.Key_Up: return "Up";
        case Qt.Key_Down: return "Down";
        case Qt.Key_Home: return "Home";
        case Qt.Key_End: return "End";
        }
        if (ctrl && event.key === Qt.Key_BracketLeft)
            return "Esc";
        if (ctrl || alt)
            return ctrl && !alt && event.key >= Qt.Key_A && event.key <= Qt.Key_Z
                   ? "C-" + String.fromCharCode(event.key + 32) : "";
        return event.text.length === 1 && event.text >= " " ? event.text : "";
    }

    /// Takes the key when the scheme handles it (true).
    function handle(event) {
        if (scheme === "vim")
            return vimKey(event);
        if (scheme === "nano")
            return nanoKey(event);
        return false;
    }

    function vimKey(event) {
        const k = name(event);
        const a = view.area;
        if (k === "" || (k.startsWith("C-") && k !== "C-r"))
            return false;
        const visual = vim.mode === "visual" || vim.mode === "vline";
        const p = visual ? vpos : a.cursorPosition;
        const r = Vim.key(vim, a.text, p, k, view.indentUnit);
        vim = r.st;
        if (r.handled === false)
            return false;
        if (view.readOnly && (r.edit || r.undo || r.redo)) {
            vim.mode = "normal";
            return true;
        }
        if (r.edit)
            view.helper.replaceRange(r.edit.start, r.edit.end, r.edit.text);
        for (let i = 0; i < (r.undo || 0); ++i)
            a.undo();
        for (let i = 0; i < (r.redo || 0); ++i)
            a.redo();
        if (r.sel) {
            vpos = r.pos;
            a.select(r.sel[0], r.sel[1]);
        } else if (r.pos !== undefined) {
            a.cursorPosition = Math.max(0, Math.min(r.pos, a.length));
        } else if (r.undo || r.redo || (visual && vim.mode === "normal")) {
            a.cursorPosition = Math.min(a.selectionStart, a.length);
        }
        if (r.cmd)
            command(r.cmd.name);
        return true;
    }

    function nanoKey(event) {
        const a = view.area, ctrl = event.modifiers & Qt.ControlModifier, alt = event.modifiers & Qt.AltModifier;
        if (event.key === Qt.Key_Control || event.key === Qt.Key_Alt || event.key === Qt.Key_Shift
                || event.key === Qt.Key_Meta)
            return false;   // a modifier on its own doesn't break a run of cuts
        const wasCut = lastWasCut;
        lastWasCut = false;
        if (alt && !ctrl) {
            if (event.key === Qt.Key_U) { a.undo(); return true; }
            if (event.key === Qt.Key_E) { a.redo(); return true; }
            if (event.key === Qt.Key_6 || event.key === Qt.Key_AsciiCircum) {
                cut = Nano.cut(a.text, a.selectionStart, a.selectionEnd, cut, false, true).buf;
                a.deselect();
                return true;
            }
            return false;
        }
        if (!ctrl || alt)
            return false;
        switch (event.key) {
        case Qt.Key_O: command("save"); return true;
        case Qt.Key_X: command("close"); return true;
        case Qt.Key_W: command("find"); return true;
        case Qt.Key_Backslash: command("replace"); return true;
        case Qt.Key_Underscore: case Qt.Key_Minus: case Qt.Key_Slash: command("goToLine"); return true;
        case Qt.Key_R: command("open"); return true;
        case Qt.Key_G: nanoHelp = !nanoHelp; return true;
        case Qt.Key_C: command("where"); return true;
        case Qt.Key_A: a.cursorPosition = a.text.lastIndexOf("\n", a.cursorPosition - 1) + 1; return true;
        case Qt.Key_E: {
            const e = a.text.indexOf("\n", a.cursorPosition);
            a.cursorPosition = e < 0 ? a.length : e;
            return true;
        }
        case Qt.Key_K: {
            if (view.readOnly)
                return true;
            const r = Nano.cut(a.text, a.selectionStart, a.selectionEnd, cut, wasCut, false);
            cut = r.buf;
            if (r.edit)
                view.helper.replaceRange(r.edit.start, r.edit.end, r.edit.text);
            a.cursorPosition = Math.min(r.pos, a.length);
            lastWasCut = true;
            return true;
        }
        case Qt.Key_U: {
            const r = view.readOnly ? null : Nano.paste(a.text, a.cursorPosition, cut);
            if (r) {
                view.helper.replaceRange(r.edit.start, r.edit.end, r.edit.text);
                a.cursorPosition = r.pos;
            }
            return true;
        }
        }
        return false;
    }
}
