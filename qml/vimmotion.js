.pragma library
// Vim keys, part one: where the motions go (h j k l w b e 0 ^ $ gg G { } f F t T %), on the
// plain text with no Qt calls. vim.js turns keys into these and the edits they make.

function lineStart(t, p) { return t.lastIndexOf("\n", p - 1) + 1; }
function lineEnd(t, p) { const i = t.indexOf("\n", p); return i < 0 ? t.length : i; }
/// The last character of the line (the cursor's rightmost place in normal mode).
function lastChar(t, p) { return Math.max(lineStart(t, p), lineEnd(t, p) - 1); }
function firstNonBlank(t, p) {
    let i = lineStart(t, p);
    const e = lineEnd(t, p);
    while (i < e && (t[i] === " " || t[i] === "\t"))
        i++;
    return i;
}
/// 0-based line of p, and where line n starts (clamped to the last line).
function lineOf(t, p) { let n = 0, i = -1; while ((i = t.indexOf("\n", i + 1)) >= 0 && i < p) n++; return n; }
function lineCount(t) { return t.split("\n").length; }
function startOfLine(t, n) {
    let p = 0;
    for (let i = 0; i < n; ++i) {
        const nl = t.indexOf("\n", p);
        if (nl < 0)
            break;
        p = nl + 1;
    }
    return p;
}
/// Word classes: 0 space, 1 word, 2 punctuation; -1 past the end.
function cls(c) {
    if (c === undefined)
        return -1;
    if (/\s/.test(c))
        return 0;
    return /\w/.test(c) || c.toLowerCase() !== c.toUpperCase() ? 1 : 2;
}

function wordForward(t, p) {
    const c = cls(t[p]);
    if (c > 0)
        while (p < t.length && cls(t[p]) === c)
            p++;
    while (p < t.length && cls(t[p]) === 0) {
        if (t[p] === "\n" && t[p + 1] === "\n")
            return p + 1;   // an empty line counts as a word
        p++;
    }
    return p;
}
function wordBack(t, p) {
    if (p > 0)
        p--;
    while (p > 0 && cls(t[p]) === 0)
        p--;
    const c = cls(t[p]);
    while (p > 0 && cls(t[p - 1]) === c)
        p--;
    return p;
}
function wordEnd(t, p) {
    p++;
    while (p < t.length && cls(t[p]) === 0)
        p++;
    const c = cls(t[p]);
    while (p + 1 < t.length && cls(t[p + 1]) === c)
        p++;
    return Math.min(p, Math.max(0, t.length - 1));
}
function paragraph(t, p, dir) {
    let l = lineOf(t, p);
    const last = lineCount(t) - 1;
    const lines = t.split("\n");
    while (l + dir >= 0 && l + dir <= last && lines[l + dir].trim() === "")
        l += dir;
    while (l + dir >= 0 && l + dir <= last && lines[l + dir].trim() !== "")
        l += dir;
    l += dir;
    if (l < 0)
        return 0;
    if (l > last)
        return t.length;
    return startOfLine(t, l);
}
function matchBracket(t, p) {
    const open = "([{", close = ")]}";
    let i = p;
    const e = lineEnd(t, p);
    while (i < e && open.indexOf(t[i]) < 0 && close.indexOf(t[i]) < 0)
        i++;
    if (i >= e)
        return -1;
    const o = open.indexOf(t[i]), c = close.indexOf(t[i]);
    const a = o >= 0 ? t[i] : open[c], b = o >= 0 ? close[o] : t[i], dir = o >= 0 ? 1 : -1;
    for (let depth = 0, j = i; j >= 0 && j < t.length; j += dir) {
        if (t[j] === a)
            depth += dir;
        else if (t[j] === b)
            depth -= dir;
        if (depth === 0)
            return j;
    }
    return -1;
}

/// Where motion `m` goes from p, n times: {pos, linewise, inclusive}, or null when it can't.
/// `arg` is the character for f F t T; `col` the column j and k aim for; `explicit` whether a
/// count was typed (G and gg go to that line).
function motion(m, t, p, n, arg, col, explicit) {
    const ls = lineStart(t, p), le = lineEnd(t, p);
    switch (m) {
    case "h": case "Left": return { pos: Math.max(ls, p - n) };
    case "l": case "Right": case " ": return { pos: Math.min(le, p + n) };
    case "j": case "k": case "Down": case "Up": {
        const down = m === "j" || m === "Down";
        const target = Math.max(0, Math.min(lineCount(t) - 1, lineOf(t, p) + (down ? n : -n)));
        const s = startOfLine(t, target);
        return { pos: Math.min(s + (col >= 0 ? col : p - ls), lastChar(t, s)), linewise: true };
    }
    case "w": { let q = p; for (let i = 0; i < n; ++i) q = wordForward(t, q); return { pos: q }; }
    case "b": { let q = p; for (let i = 0; i < n; ++i) q = wordBack(t, q); return { pos: q }; }
    case "e": { let q = p; for (let i = 0; i < n; ++i) q = wordEnd(t, q); return { pos: q, inclusive: true }; }
    case "0": case "Home": return { pos: ls };
    case "^": return { pos: firstNonBlank(t, p) };
    case "$": case "End": {
        const s = startOfLine(t, Math.min(lineCount(t) - 1, lineOf(t, p) + n - 1));
        return { pos: Math.max(s, lineEnd(t, s) - 1), inclusive: true };
    }
    case "G": case "gg": {
        const line = explicit ? n - 1 : (m === "G" ? lineCount(t) - 1 : 0);
        return { pos: firstNonBlank(t, startOfLine(t, Math.max(0, line))), linewise: true };
    }
    case "{": case "}": {
        let q = p;
        for (let i = 0; i < n; ++i) q = paragraph(t, q, m === "}" ? 1 : -1);
        return { pos: Math.min(q, t.length) };
    }
    case "f": case "t": {
        let q = p;
        for (let i = 0; i < n && q >= 0; ++i) q = t.indexOf(arg, q + 1 + (m === "t" && i === 0 ? 1 : 0));
        if (q < 0 || q >= le)
            return null;
        return { pos: m === "t" ? q - 1 : q, inclusive: true };
    }
    case "F": case "T": {
        let q = p;
        for (let i = 0; i < n && q >= 0; ++i) q = t.lastIndexOf(arg, q - 1 - (m === "T" && i === 0 ? 1 : 0));
        if (q < ls)
            return null;
        return { pos: m === "T" ? q + 1 : q };
    }
    case "%": { const q = matchBracket(t, p); return q < 0 ? null : { pos: q, inclusive: true }; }
    }
    return null;
}

/// A motion's keys, so vim.js knows one when it sees it ("g" and f F t T wait for more).
var MOTIONS = ["h", "j", "k", "l", "w", "b", "e", "0", "^", "$", "G", "{", "}", "%",
               "Left", "Right", "Up", "Down", "Home", "End", " "];
