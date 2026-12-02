.pragma library
.import "vimmotion.js" as M
// nano keys (setting `keys` = nano): the cut buffer. Ctrl+K cuts the line (or the selection), and
// cuts in a row add to the buffer; Alt+6 copies the line; Ctrl+U pastes it all back. No Qt calls.

/// Cut (or with `copy`, copy) the selection, or the cursor's whole line. `append`: the last key
/// was a cut too, so this adds to `buf`. Returns {edit or null, buf, pos}.
function cut(t, s, e, buf, append, copy) {
    let a = Math.min(s, e), b = Math.max(s, e);
    if (a === b) {
        a = M.lineStart(t, a);
        b = Math.min(t.length, M.lineEnd(t, a) + 1);
    }
    const piece = t.slice(a, b);
    const next = (append ? buf : "") + piece;
    if (copy || a === b)
        return { edit: null, buf: next, pos: copy ? Math.max(s, e) : a };
    return { edit: { start: a, end: b, text: "" }, buf: next, pos: a };
}

/// Ctrl+U: the buffer at the cursor (a whole-line cut goes back at the line's start).
function paste(t, pos, buf) {
    if (!buf)
        return null;
    const at = buf.endsWith("\n") ? M.lineStart(t, pos) : pos;
    return { edit: { start: at, end: at, text: buf }, pos: at + buf.length };
}

/// The help bar's entries: [keys, what].
var HELP = [["^O", "Save"], ["^X", "Close"], ["^K", "Cut"], ["^U", "Paste"], ["M-6", "Copy"],
            ["^W", "Find"], ["^\\", "Replace"], ["^_", "Go to line"], ["M-U", "Undo"],
            ["M-E", "Redo"], ["^A", "Line start"], ["^E", "Line end"], ["^C", "Where am I"],
            ["^R", "Open"], ["^G", "Hide help"]];
