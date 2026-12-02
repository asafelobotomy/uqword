.pragma library
.import "vimmotion.js" as M
.import "logic.js" as Logic
// Vim keys, part two: what operators (d c y > < ~ u U) and p/P do, searching, and the : and /
// lines (w q q! wq x wa qa, a line number, s/// and %s///). No Qt calls. vim.js uses these.

function copy(st) { return Object.assign({}, st, { reg: st.reg }); }
function reset(st) { st.count = ""; st.op = ""; st.opCount = ""; st.pending = ""; return st; }
function num(st) { return (Number(st.opCount) || 1) * (Number(st.count) || 1); }
function explicit(st) { return st.count !== "" || st.opCount !== ""; }

/// A result: the state, and the edit {start, end, text} to make, where the cursor goes, the
/// selection to show [a, b], or a command for the window ({name, arg}).
function out(st, extra) { return Object.assign({ st: st }, extra || {}); }

/// Normal mode keeps the cursor on a character, never past the line's end.
function clamp(t, p) { return Math.max(0, Math.min(p, M.lastChar(t, Math.min(p, t.length)))); }

function edited(t, e) { return t.slice(0, e.start) + e.text + t.slice(e.end); }

/// Operator `op` on [a, b): d c y > < ~ u U.
function operate(st, t, op, a, b, linewise, unit) {
    st.mode = "normal";
    const text = t.slice(a, b);
    if (op === "y" || op === "d" || op === "c")
        st.reg = { text: linewise && !text.endsWith("\n") ? text + "\n" : text, lines: linewise };
    if (op === "y")
        return out(st, { pos: a });
    if (op === ">" || op === "<") {
        const e = Logic.indentLines(t, a, Math.max(a, b - 1), unit, op === "<");
        return out(st, { edit: e, pos: M.firstNonBlank(edited(t, e), e.start) });
    }
    if (op === "~" || op === "u" || op === "U") {
        const s = op === "u" ? text.toLowerCase() : op === "U" ? text.toUpperCase()
            : text.split("").map(c => c === c.toUpperCase() ? c.toLowerCase() : c.toUpperCase()).join("");
        return out(st, { edit: { start: a, end: b, text: s }, pos: a });
    }
    if (op === "c") {
        st.mode = "insert";
        if (linewise) {
            const s = M.firstNonBlank(t, a);
            return out(st, { edit: { start: s, end: t[b - 1] === "\n" ? b - 1 : b, text: "" }, pos: s });
        }
        return out(st, { edit: { start: a, end: b, text: "" }, pos: a });
    }
    // d: a whole last line takes the line break before it.
    const e = { start: linewise && b >= t.length && a > 0 ? a - 1 : a, end: b, text: "" };
    const nt = edited(t, e);
    const p = Math.min(e.start, nt.length);
    return out(st, { edit: e, pos: linewise ? M.firstNonBlank(nt, M.lineStart(nt, p)) : clamp(nt, p) });
}

/// An operator over a motion from p.
function withMotion(st, t, p, m, arg, unit) {
    const n = num(st), op = st.op;
    if (op === "c" && m === "w" && M.cls(t[p]) > 0)
        m = "e";    // cw changes to the end of the word, like Vim
    const r = M.motion(m, t, p, n, arg, -1, explicit(st));
    reset(st);
    if (!r)
        return out(st);
    let a = Math.min(p, r.pos), b = Math.max(p, r.pos);
    if (r.linewise) {
        a = M.lineStart(t, a);
        b = Math.min(t.length, M.lineEnd(t, b) + 1);
    } else if (r.inclusive) {
        b = Math.min(t.length, b + 1);
    } else if (m === "w" && M.lineOf(t, b) > M.lineOf(t, a)) {
        b = Math.max(a, M.lineEnd(t, a));   // dw at the end of a line keeps the line break
    }
    if (a === b && op !== "c")
        return out(st);
    return operate(st, t, op, a, b, !!r.linewise, unit);
}

function put(st, t, p, before) {
    const n = Number(st.count) || 1, reg = st.reg;
    reset(st);
    if (!reg.text)
        return out(st);
    const body = reg.text.repeat(n);
    if (reg.lines) {
        if (before) {
            const at = M.lineStart(t, p);
            return out(st, { edit: { start: at, end: at, text: body }, pos: M.firstNonBlank(edited(t, { start: at, end: at, text: body }), at) });
        }
        const le = M.lineEnd(t, p);
        const e = le < t.length ? { start: le + 1, end: le + 1, text: body }
                                : { start: t.length, end: t.length, text: "\n" + body.slice(0, -1) };
        const at = le < t.length ? le + 1 : t.length + 1;
        return out(st, { edit: e, pos: M.firstNonBlank(edited(t, e), at) });
    }
    const at = before || t[p] === undefined || t[p] === "\n" ? p : p + 1;
    return out(st, { edit: { start: at, end: at, text: body }, pos: at + body.length - 1 });
}

function find(t, p, q, back) {
    if (!q)
        return -1;
    let re;
    try { re = new RegExp(q, "g"); } catch (e) { re = new RegExp(q.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"), "g"); }
    const hits = [];
    let m;
    while ((m = re.exec(t)) !== null && hits.length < 100000) {
        hits.push(m.index);
        if (m[0] === "")
            re.lastIndex++;
    }
    if (hits.length === 0)
        return -1;
    if (back) {
        for (let i = hits.length - 1; i >= 0; --i)
            if (hits[i] < p)
                return hits[i];
        return hits[hits.length - 1];
    }
    for (const h of hits)
        if (h > p)
            return h;
    return hits[0];
}

/// A finished : line.
function exCommand(st, t, p, line) {
    const c = line.trim();
    st.mode = "normal";
    const names = { w: "save", q: "close", "q!": "closeForce", wq: "saveClose", x: "saveClose",
                    wa: "saveAll", qa: "quit", "qa!": "quit", "wqa": "saveQuit", "xa": "saveQuit" };
    if (names[c])
        return out(st, { cmd: { name: names[c] } });
    if (/^\d+$/.test(c))
        return out(st, { pos: M.firstNonBlank(t, M.startOfLine(t, Math.max(0, Number(c) - 1))) });
    if (c === "$")
        return out(st, { pos: M.firstNonBlank(t, M.startOfLine(t, M.lineCount(t) - 1)) });
    const s = c.match(/^(%?)s\/((?:[^\/\\]|\\.)*)\/((?:[^\/\\]|\\.)*)\/?([gi]*)$/);
    if (s) {
        let re;
        try { re = new RegExp(s[2], s[4].indexOf("i") >= 0 ? "i" : ""); } catch (e) { st.msg = "Bad pattern: " + s[2]; return out(st); }
        const flags = (s[4].indexOf("g") >= 0 ? "g" : "") + (s[4].indexOf("i") >= 0 ? "i" : "") + "m";
        const a = s[1] ? 0 : M.lineStart(t, p), b = s[1] ? t.length : M.lineEnd(t, p);
        const body = t.slice(a, b);
        const rep = s[3].replace(/\\\//g, "/").replace(/\\(\d)/g, "$$$1").replace(/&/g, "$$&");
        const next = s[1] || s[4].indexOf("g") >= 0
            ? body.split("\n").map(l => l.replace(new RegExp(re.source, flags), rep)).join("\n")
            : body.replace(new RegExp(re.source, flags.replace("g", "")), rep);
        if (next === body) {
            st.msg = "Not found: " + s[2];
            return out(st);
        }
        return out(st, { edit: { start: a, end: b, text: next }, pos: a });
    }
    st.msg = "Not a command: " + c;
    return out(st);
}

/// The : or / line being typed.
function lineKey(st, t, p, k) {
    if (k === "Esc") {
        st.mode = "normal";
        return out(st);
    }
    if (k === "BS") {
        st.line = st.line.slice(0, -1);
        if (st.line === "")
            st.mode = "normal";
        return out(st);
    }
    if (k === "Enter") {
        const body = st.line.slice(1);
        if (st.line[0] === ":")
            return exCommand(st, t, p, body);
        st.mode = "normal";
        st.search = { q: body || (st.search && st.search.q), back: st.line[0] === "?" };
        const q = find(t, p, st.search.q, st.search.back);
        if (q < 0)
            st.msg = "Not found: " + st.search.q;
        return out(st, q < 0 ? {} : { pos: q });
    }
    if (k.length === 1)
        st.line += k;
    return out(st);
}
