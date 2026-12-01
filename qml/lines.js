.pragma library
.import "logic.js" as Logic
// Line tools (the Lines menu): sort, remove duplicates, trim spaces, change case. Each acts on
// the lines the selection touches, or on the whole text without one, and returns one edit
// {start, end, text, selStart, selEnd} for EditorView.apply (null when nothing would change).

/// The block to work on: the touched whole lines, or everything when nothing is selected.
function block(text, selStart, selEnd) {
    if (selStart === selEnd)
        return { start: 0, end: text.length, text: text };
    return Logic.linesOf(text, selStart, selEnd);
}

/// Replaces the block with `out`, selecting the result. null when nothing changed.
function edit(b, out) {
    if (out === b.text)
        return null;
    return { start: b.start, end: b.end, text: out, selStart: b.start, selEnd: b.start + out.length };
}

/// The block's lines run through f(lines) -> lines. A final line break stays where it was.
function mapLines(text, selStart, selEnd, f) {
    const b = block(text, selStart, selEnd);
    const tail = b.text.endsWith("\n");
    const lines = (tail ? b.text.slice(0, -1) : b.text).split("\n");
    return edit(b, f(lines).join("\n") + (tail ? "\n" : ""));
}

/// Natural order: case ignored, runs of digits compared as numbers ("2" before "10"). Qt's
/// JavaScript has no Intl, so this splits the text itself.
function naturalCompare(x, y) {
    const a = x.toLowerCase().match(/\d+|\D+/g) || [], b = y.toLowerCase().match(/\d+|\D+/g) || [];
    for (let i = 0; i < Math.min(a.length, b.length); ++i) {
        if (a[i] === b[i])
            continue;
        const na = /^\d/.test(a[i]), nb = /^\d/.test(b[i]);
        if (na && nb && Number(a[i]) !== Number(b[i]))
            return Number(a[i]) - Number(b[i]);
        return a[i].localeCompare(b[i]);
    }
    return a.length - b.length || (x < y ? -1 : x > y ? 1 : 0);
}

/// Sorted A to Z (numbers in number order: 2 before 10; case ignored), or Z to A.
function sortLines(text, selStart, selEnd, descending) {
    return mapLines(text, selStart, selEnd, lines => {
        const out = lines.slice().sort(naturalCompare);
        return descending ? out.reverse() : out;
    });
}

/// Repeated lines removed, keeping the first of each, in their order.
function uniqueLines(text, selStart, selEnd) {
    return mapLines(text, selStart, selEnd, lines => {
        const seen = new Set();
        return lines.filter(l => !seen.has(l) && seen.add(l));
    });
}

/// Spaces and tabs at the ends of lines removed.
function trimLines(text, selStart, selEnd) {
    return mapLines(text, selStart, selEnd, lines => lines.map(l => l.replace(/[ \t]+$/, "")));
}

/// Blank lines (only spaces or nothing) removed.
function dropBlankLines(text, selStart, selEnd) {
    return mapLines(text, selStart, selEnd, lines => lines.filter(l => l.trim() !== ""));
}

/// Letters (any script), digits, _ and apostrophes: what a word at the cursor is made of.
function isWordChar(c) {
    return /[\w'’]/.test(c) || c.toLowerCase() !== c.toUpperCase();
}

/// "upper", "lower" or "title" case: the selection itself, or the word at the cursor.
function changeCase(text, selStart, selEnd, mode) {
    let a = Math.min(selStart, selEnd), b = Math.max(selStart, selEnd);
    if (a === b) {
        while (a > 0 && isWordChar(text[a - 1]))
            a--;
        while (b < text.length && isWordChar(text[b]))
            b++;
    }
    const s = text.slice(a, b);
    let out = s;
    if (mode === "upper")
        out = s.toUpperCase();
    else if (mode === "lower")
        out = s.toLowerCase();
    else
        out = s.toLowerCase().replace(/(^|[\s\-\/.,;:!?()"])([^\s\-\/.,;:!?()"])/g, (m, p, c) => p + c.toUpperCase());
    return edit({ start: a, end: b, text: s }, out);
}
