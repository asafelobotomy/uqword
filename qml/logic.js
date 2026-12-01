.pragma library
// Pure helpers for uQword's window: text edits worked out as {start, end, text, selStart,
// selEnd} (the window applies them as one undo step), Markdown formatting, and what the bars
// show. No Qt calls, so tests/gui/logic.test.mjs runs them with Node.

/// Where the line holding `pos` starts and ends.
function lineBounds(text, pos) {
    const start = text.lastIndexOf("\n", pos - 1) + 1;
    let end = text.indexOf("\n", pos);
    if (end < 0)
        end = text.length;
    return { start: start, end: end };
}

/// The whole lines a selection touches (a selection ending at a line's start leaves that
/// line out).
function linesOf(text, selStart, selEnd) {
    const a = Math.min(selStart, selEnd), b = Math.max(selStart, selEnd);
    const first = lineBounds(text, a);
    const lastPos = b > a && text[b - 1] === "\n" ? b - 1 : b;
    const last = lineBounds(text, Math.max(a, lastPos));
    return { start: first.start, end: last.end, text: text.slice(first.start, last.end) };
}

/// What one press of Tab inserts.
function indentUnit(useTabs, width) {
    return useTabs ? "\t" : " ".repeat(width > 0 ? width : 4);
}

/// Tab on a selection: every touched line indented (or outdented with `outdent`).
function indentLines(text, selStart, selEnd, unit, outdent) {
    const l = linesOf(text, selStart, selEnd);
    const width = unit === "\t" ? 1 : unit.length;
    let firstDelta = 0, total = 0;
    const out = l.text.split("\n").map((line, i) => {
        let next;
        if (!outdent)
            next = line.length ? unit + line : line;
        else if (line.startsWith("\t"))
            next = line.slice(1);
        else {
            let n = 0;
            while (n < width && line[n] === " ")
                n++;
            next = line.slice(n);
        }
        const delta = next.length - line.length;
        if (i === 0)
            firstDelta = delta;
        total += delta;
        return next;
    }).join("\n");
    const a = Math.min(selStart, selEnd), b = Math.max(selStart, selEnd);
    return { start: l.start, end: l.end, text: out,
             selStart: Math.max(l.start, a + firstDelta), selEnd: b + total };
}

/// Line comments on or off for the touched lines: off when every non-blank line has one.
function toggleComment(text, selStart, selEnd, marker) {
    if (!marker)
        return null;
    const l = linesOf(text, selStart, selEnd);
    const lines = l.text.split("\n");
    const filled = lines.filter(s => s.trim() !== "");
    const commented = filled.length > 0 && filled.every(s => s.trimStart().startsWith(marker));
    const indent = Math.min(...filled.map(s => s.length - s.trimStart().length).concat([Infinity]));
    const out = lines.map(s => {
        if (s.trim() === "")
            return s;
        if (commented) {
            const at = s.indexOf(marker);
            const after = s.slice(at + marker.length);
            return s.slice(0, at) + (after.startsWith(" ") ? after.slice(1) : after);
        }
        const cut = indent === Infinity ? 0 : indent;
        return s.slice(0, cut) + marker + " " + s.slice(cut);
    }).join("\n");
    return { start: l.start, end: l.end, text: out, selStart: l.start, selEnd: l.start + out.length };
}

/// Enter: the new line starts at the indent of this one (one more after an opening bracket or
/// a colon), and Markdown lists carry on ("- ", "1. " becomes "2. ", "- [ ] ").
function newline(text, pos, autoIndent, unit, markdown) {
    const l = lineBounds(text, pos);
    const before = text.slice(l.start, pos);
    let indent = autoIndent ? before.match(/^[ \t]*/)[0] : "";
    if (markdown) {
        const m = before.match(/^([ \t]*)([-*+] \[[ xX]\] |[-*+] |(\d+)([.)]) |> )(.*)$/);
        if (m) {
            if (m[5].trim() === "")
                // An empty item ends the list: the marker goes.
                return { start: l.start, end: pos, text: "", selStart: l.start, selEnd: l.start };
            let marker = m[2];
            if (m[3] !== undefined)
                marker = (parseInt(m[3], 10) + 1) + m[4] + " ";
            else if (/\[[ xX]\]/.test(marker))
                marker = marker.replace(/\[[xX]\]/, "[ ]");
            const ins = "\n" + m[1] + marker;
            return { start: pos, end: pos, text: ins, selStart: pos + ins.length, selEnd: pos + ins.length };
        }
    }
    if (autoIndent && !markdown && /[{\[(:]\s*$/.test(before))
        indent += unit;
    const ins = "\n" + indent;
    return { start: pos, end: pos, text: ins, selStart: pos + ins.length, selEnd: pos + ins.length };
}

const PAIRS = { "(": ")", "[": "]", "{": "}", "\"": "\"", "'": "'", "`": "`" };

/// Typing an opening bracket or quote: wraps a selection, or adds the closing one when the next
/// character is space or the end. null when the key should be typed as usual.
function autoPair(text, selStart, selEnd, ch) {
    const close = PAIRS[ch];
    if (!close)
        return null;
    const a = Math.min(selStart, selEnd), b = Math.max(selStart, selEnd);
    if (b > a)
        return { start: a, end: b, text: ch + text.slice(a, b) + close, selStart: a + 1, selEnd: b + 1 };
    const next = text[a] || "";
    const prev = text[a - 1] || "";
    if (next !== "" && !/[\s)\]},;]/.test(next))
        return null;
    if ((ch === "'" || ch === "\"" || ch === "`") && /\w/.test(prev))
        return null;
    return { start: a, end: a, text: ch + close, selStart: a + 1, selEnd: a + 1 };
}

/// Whether typing `ch` at `pos` should just step over the same closing character.
function skipsClose(text, pos, ch) {
    return (ch === ")" || ch === "]" || ch === "}" || ch === "\"" || ch === "'" || ch === "`")
        && text[pos] === ch;
}

/// Backspace between an empty pair "()" removes both.
function deletesPair(text, pos) {
    return pos > 0 && PAIRS[text[pos - 1]] !== undefined && PAIRS[text[pos - 1]] === text[pos];
}

/// "notes.md — uQword", "• notes.md — uQword" when unsaved, "uQword" with nothing open.
function windowTitle(doc) {
    if (!doc)
        return "uQword";
    return (doc.modified ? "• " : "") + (doc.name || "Untitled") + " — uQword";
}

/// "Ln 12, Col 4" and the selection, for the status bar.
function position(line, column, selected) {
    let s = "Ln " + (line + 1) + ", Col " + (column + 1);
    if (selected > 0)
        s += " (" + selected + " selected)";
    return s;
}

/// Words and characters of a text: "1,204 words · 6,880 characters".
function counts(text) {
    const words = (String(text).match(/[^\s]+/g) || []).length;
    const fmt = n => String(n).replace(/\B(?=(\d{3})+(?!\d))/g, ",");
    return fmt(words) + (words === 1 ? " word" : " words") + " · " + fmt(text.length)
        + (text.length === 1 ? " character" : " characters");
}

/// The name a new document gets: "Untitled", "Untitled 2"... not one already open.
function untitledName(taken) {
    if (taken.indexOf("Untitled") < 0)
        return "Untitled";
    for (let n = 2; ; n++)
        if (taken.indexOf("Untitled " + n) < 0)
            return "Untitled " + n;
}

/// A file name for saving a new document: its first heading or line, made safe, plus ".md"
/// for Markdown and ".txt" otherwise.
function suggestName(text, markdown) {
    const first = String(text).split("\n").map(s => s.replace(/^#+\s*/, "").trim()).find(s => s !== "") || "Untitled";
    const safe = first.replace(/[\/\\:*?"<>|\u0000-\u001f]/g, " ").replace(/\s+/g, " ").trim().slice(0, 60);
    return (safe || "Untitled") + (markdown ? ".md" : ".txt");
}

/// Ctrl+D: the touched lines copied below them, with the copy selected the same way.
function duplicateLines(text, selStart, selEnd) {
    const l = linesOf(text, selStart, selEnd);
    const ins = "\n" + l.text;
    const shift = ins.length;
    return { start: l.end, end: l.end, text: ins, selStart: selStart + shift, selEnd: selEnd + shift };
}

/// Ctrl+Shift+K: the touched lines removed, with their line break.
function deleteLines(text, selStart, selEnd) {
    const l = linesOf(text, selStart, selEnd);
    let start = l.start, end = l.end;
    if (end < text.length)
        end += 1;
    else if (start > 0)
        start -= 1;
    const at = Math.min(start + (start > 0 && end === l.end ? 1 : 0), text.length - (end - start));
    return { start: start, end: end, text: "", selStart: Math.max(0, at), selEnd: Math.max(0, at) };
}

/// Alt+Up / Alt+Down: the touched lines swapped with the line above or below. null at the edge.
function moveLines(text, selStart, selEnd, dir) {
    const l = linesOf(text, selStart, selEnd);
    if (dir < 0) {
        if (l.start === 0)
            return null;
        const above = lineBounds(text, l.start - 1);
        const moved = l.text + "\n" + text.slice(above.start, above.end);
        const shift = above.start - l.start;
        return { start: above.start, end: l.end, text: moved, selStart: selStart + shift, selEnd: selEnd + shift };
    }
    if (l.end >= text.length)
        return null;
    const below = lineBounds(text, l.end + 1);
    const moved = text.slice(below.start, below.end) + "\n" + l.text;
    const shift = below.end - below.start + 1;
    return { start: l.start, end: below.end, text: moved, selStart: selStart + shift, selEnd: selEnd + shift };
}

/// "just now", "5 min ago", "3 h ago", "yesterday", "12 Nov" or "12 Nov 2025" for a note's time.
function ago(ms, now) {
    const s = Math.max(0, (now - ms) / 1000);
    if (s < 60)
        return "just now";
    if (s < 3600)
        return Math.floor(s / 60) + " min ago";
    const d = new Date(ms), n = new Date(now);
    const sameDay = d.toDateString() === n.toDateString();
    if (sameDay)
        return Math.floor(s / 3600) + " h ago";
    const y = new Date(now - 86400000);
    if (d.toDateString() === y.toDateString())
        return "yesterday";
    const months = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];
    return d.getDate() + " " + months[d.getMonth()] + (d.getFullYear() === n.getFullYear() ? "" : " " + d.getFullYear());
}
