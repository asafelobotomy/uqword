.pragma library
.import "vimmotion.js" as M
.import "vimops.js" as O
// Vim keys for the editor (setting `keys` = vim): normal, insert, visual and visual-line modes,
// counts, motions (vimmotion.js), operators d c y > < g~ gu gU with a motion or doubled for
// lines, i a I A o O x X D C Y s S p P J r ~ u Ctrl+R, / ? n N * #, f F t T ; , and the : line
// (vimops.js). No Qt calls: key() takes the state, the text and the cursor, and says what to do;
// VimKeys.qml does it.

function initial() {
    return { mode: "normal", count: "", op: "", opCount: "", pending: "", anchor: 0, col: -1,
             reg: { text: "", lines: false }, line: "", search: null, find: null, msg: "" };
}

/// What the status bar shows: the mode, the keys typed so far, or the : and / line.
function modeText(st) {
    if (st.mode === "cmd" || st.mode === "search")
        return st.line;
    if (st.msg)
        return st.msg;
    const pend = st.opCount + st.op + st.count + st.pending;
    const name = { insert: "-- INSERT --", visual: "-- VISUAL --", vline: "-- VISUAL LINE --" }[st.mode];
    return (name || "NORMAL") + (pend ? "  " + pend : "");
}

/// One key. `k` is the typed character, or Esc, Enter, BS, Tab, C-r, Left, Right, Up, Down,
/// Home, End. In the result, `handled: false` means the editor takes the key itself (insert
/// mode); otherwise: the new state, and an edit {start, end, text}, where the cursor goes
/// (`pos`), a selection [a, b) to show (`sel`), undo/redo, or a window command (`cmd`).
function key(state, t, p, k, unit) {
    const st = O.copy(state);
    st.msg = "";
    if (st.mode === "insert") {
        if (k !== "Esc")
            return O.out(st, { handled: false });
        st.mode = "normal";
        return O.out(st, { pos: p > M.lineStart(t, p) ? p - 1 : p });
    }
    if (st.mode === "cmd" || st.mode === "search")
        return O.lineKey(st, t, p, k);
    return normal(st, t, p, k, unit || "    ");
}

function isVisual(st) { return st.mode === "visual" || st.mode === "vline"; }

/// The visual selection as [a, b).
function selection(st, t, p) {
    const a = Math.min(st.anchor, p), b = Math.max(st.anchor, p);
    if (st.mode === "vline")
        return [M.lineStart(t, a), Math.min(t.length, M.lineEnd(t, b) + 1)];
    return [a, Math.min(t.length, b + 1)];
}
function show(st, t, pos) {
    if (!isVisual(st))
        return O.out(st, { pos: pos });
    const s = selection(st, t, pos);
    // A line selection is shown up to the last line's end, not into the next line.
    if (st.mode === "vline" && s[1] > s[0] && t[s[1] - 1] === "\n")
        s[1]--;
    return O.out(st, { pos: pos, sel: s });
}

function vertical(m) { return m === "j" || m === "k" || m === "Up" || m === "Down"; }

function motionKey(st, t, p, m, arg, unit) {
    if (st.op)
        return O.withMotion(st, t, p, m, arg, unit);
    if (vertical(m)) {
        if (st.col < 0)
            st.col = p - M.lineStart(t, p);
    } else {
        st.col = -1;
    }
    const r = M.motion(m, t, p, O.num(st), arg, st.col, O.explicit(st));
    O.reset(st);
    if (!r)
        return O.out(st);
    return show(st, t, isVisual(st) ? Math.min(r.pos, Math.max(0, t.length - 1)) : O.clamp(t, r.pos));
}

/// Lines p's line and the n-1 after it, as [a, b).
function lines(t, p, n) {
    const last = Math.min(M.lineCount(t) - 1, M.lineOf(t, p) + n - 1);
    return [M.lineStart(t, p), Math.min(t.length, M.lineEnd(t, M.startOfLine(t, last)) + 1)];
}

/// J: joins n lines from p's, with one space between.
function join(st, t, p, n) {
    let text = t, pos = p;
    for (let i = 1; i < Math.max(2, n); ++i) {
        const le = M.lineEnd(text, p);
        if (le >= text.length)
            break;
        let e = le + 1;
        while (text[e] === " " || text[e] === "\t")
            e++;
        const gap = e >= text.length || text[e] === "\n" || le === M.lineStart(text, le) || text[le - 1] === " " ? "" : " ";
        text = text.slice(0, le) + gap + text.slice(e);
        pos = le;
    }
    O.reset(st);
    st.mode = "normal";
    if (text === t)
        return O.out(st);
    const a = M.lineStart(t, p), end = M.lineEnd(t, M.startOfLine(t, Math.min(M.lineCount(t) - 1, M.lineOf(t, p) + Math.max(2, n) - 1)));
    return O.out(st, { edit: { start: a, end: end, text: text.slice(a, M.lineEnd(text, a)) }, pos: pos });
}

function visualKey(st, t, p, k, unit) {
    const s = selection(st, t, p), linewise = st.mode === "vline";
    const ops = { d: "d", x: "d", y: "y", c: "c", s: "c", ">": ">", "<": "<", "~": "~", u: "u", U: "U" };
    const lineOps = { X: "d", D: "d", Y: "y", C: "c", S: "c", R: "c" };
    if (k === "v" || k === "V") {
        const want = k === "v" ? "visual" : "vline";
        st.mode = st.mode === want ? "normal" : want;
        return show(st, t, st.mode === "normal" ? O.clamp(t, p) : p);
    }
    if (k === "o") {
        const other = st.anchor;
        st.anchor = p;
        return show(st, t, other);
    }
    if (k === "J")
        return join(st, t, Math.min(st.anchor, p), M.lineOf(t, s[1] - 1) - M.lineOf(t, s[0]) + 1);
    if (k === ":") {
        st.mode = "cmd";
        st.line = ":";
        return O.out(st);
    }
    O.reset(st);
    if (ops[k])
        return O.operate(st, t, ops[k], s[0], s[1], linewise, unit);
    if (lineOps[k]) {
        const l = lines(t, s[0], M.lineOf(t, Math.max(s[0], s[1] - 1)) - M.lineOf(t, s[0]) + 1);
        return O.operate(st, t, lineOps[k], l[0], l[1], true, unit);
    }
    return O.out(st);
}

/// After a key that waits for one more: f F t T r, or g.
function pendingKey(st, t, p, k, unit) {
    const pend = st.pending;
    st.pending = "";
    if (k === "Esc" || k.length !== 1)
        return O.out(O.reset(st));
    if ("fFtT".indexOf(pend) >= 0) {
        st.find = { m: pend, c: k };
        return motionKey(st, t, p, pend, k, unit);
    }
    if (pend === "r") {
        const n = O.num(st);
        O.reset(st);
        if (p + n > M.lineEnd(t, p))
            return O.out(st);
        return O.out(st, { edit: { start: p, end: p + n, text: k.repeat(n) }, pos: p + n - 1 });
    }
    // g: gg, and g~ gu gU as operators.
    if (k === "g")
        return motionKey(st, t, p, "gg", "", unit);
    if (k === "~" || k === "u" || k === "U") {
        if (isVisual(st))
            return visualKey(st, t, p, k, unit);
        if (st.op === k)
            return doubled(st, t, p, k, unit);
        st.op = k;
        st.opCount = st.count;
        st.count = "";
        return O.out(st);
    }
    return O.out(O.reset(st));
}

function doubled(st, t, p, op, unit) {
    const l = lines(t, p, O.num(st));
    O.reset(st);
    return O.operate(st, t, op, l[0], l[1], true, unit);
}

function normal(st, t, p, k, unit) {
    if (st.pending)
        return pendingKey(st, t, p, k, unit);
    if (k === "Esc") {
        O.reset(st);
        st.mode = "normal";
        return O.out(st, { pos: O.clamp(t, p) });
    }
    if (/^[0-9]$/.test(k) && !(k === "0" && st.count === "")) {
        st.count += k;
        return O.out(st);
    }
    if ("fFtTrg".indexOf(k) >= 0 && k.length === 1) {
        st.pending = k;
        return O.out(st);
    }
    if ((k === ";" || k === ",") && st.find) {
        const flip = { f: "F", F: "f", t: "T", T: "t" };
        return motionKey(st, t, p, k === ";" ? st.find.m : flip[st.find.m], st.find.c, unit);
    }
    if (k === "BS")
        k = "h";
    if (M.MOTIONS.indexOf(k) >= 0)
        return motionKey(st, t, p, k, "", unit);
    if (k === "Enter") {
        const r = M.motion("j", t, p, O.num(st), "", -1, false);
        O.reset(st);
        return show(st, t, M.firstNonBlank(t, r.pos));
    }
    if (isVisual(st))
        return visualKey(st, t, p, k, unit);
    if (st.op && k === st.op)
        return doubled(st, t, p, k, unit);
    if ("dcy<>".indexOf(k) >= 0 && !st.op) {
        st.op = k;
        st.opCount = st.count;
        st.count = "";
        return O.out(st);
    }
    if (st.op)
        return O.out(O.reset(st));
    return command(st, t, p, k, unit);
}

/// The other normal-mode keys.
function command(st, t, p, k, unit) {
    const ls = M.lineStart(t, p), le = M.lineEnd(t, p), n = O.num(st);
    const insert = (pos, edit) => { O.reset(st); st.mode = "insert"; return O.out(st, edit ? { edit: edit, pos: pos } : { pos: pos }); };
    const as = (op, m) => { st.op = op; st.opCount = ""; return O.withMotion(st, t, p, m, "", unit); };
    switch (k) {
    case "i": return insert(p);
    case "a": return insert(t[p] === undefined || t[p] === "\n" ? p : p + 1);
    case "I": return insert(M.firstNonBlank(t, p));
    case "A": return insert(le);
    case "o": case "O": {
        const indent = t.slice(ls, M.firstNonBlank(t, p));
        return k === "o" ? insert(le + 1 + indent.length, { start: le, end: le, text: "\n" + indent })
                         : insert(ls + indent.length, { start: ls, end: ls, text: indent + "\n" });
    }
    case "x": return le === ls ? O.out(O.reset(st)) : as("d", "l");
    case "X": return as("d", "h");
    case "D": return as("d", "$");
    case "C": return as("c", "$");
    case "s": return le === ls ? insert(p) : as("c", "l");
    case "S": return doubled(st, t, p, "c", unit);
    case "Y": return doubled(st, t, p, "y", unit);
    case "p": case "P": return O.put(st, t, p, k === "P");
    case "J": { const c = n; O.reset(st); return join(st, t, p, c); }
    case "~": {
        O.reset(st);
        const b = Math.min(le, p + n);
        if (b <= p)
            return O.out(st);
        const r = O.operate(st, t, "~", p, b, false, unit);
        r.pos = Math.min(b, Math.max(ls, le - 1));
        return r;
    }
    case "u": O.reset(st); return O.out(st, { undo: n });
    case "C-r": O.reset(st); return O.out(st, { redo: n });
    case "v": case "V":
        O.reset(st);
        st.mode = k === "v" ? "visual" : "vline";
        st.anchor = p;
        return show(st, t, p);
    case ":": case "/": case "?":
        O.reset(st);
        st.mode = k === ":" ? "cmd" : "search";
        st.line = k;
        return O.out(st);
    case "n": case "N": case "*": case "#": {
        O.reset(st);
        if (k === "*" || k === "#") {
            let a = p, b = p;
            while (a > ls && M.cls(t[a - 1]) === 1) a--;
            while (b < le && M.cls(t[b]) === 1) b++;
            if (a === b)
                return O.out(st);
            st.search = { q: "\\b" + t.slice(a, b).replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "\\b", back: k === "#" };
        }
        if (!st.search)
            return O.out(st);
        const q = O.find(t, p, st.search.q, st.search.back !== (k === "N"));
        if (q < 0)
            st.msg = "Not found";
        return O.out(st, q < 0 ? {} : { pos: q });
    }
    }
    return O.out(O.reset(st));
}
