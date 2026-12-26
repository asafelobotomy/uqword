.pragma library
// Markdown formatting for the format bar and its keys: each returns {start, end, text,
// selStart, selEnd} for the window to apply as one undo step. Pure, tested with Node.
.import "logic.js" as Logic

/// Bold, italic, strike-through, inline code: wraps the selection (or the word at the cursor),
/// or unwraps it when it is already wrapped.
function wrap(text, selStart, selEnd, mark) {
    let a = Math.min(selStart, selEnd), b = Math.max(selStart, selEnd);
    if (a === b) {
        while (a > 0 && /\w/.test(text[a - 1]))
            a--;
        while (b < text.length && /\w/.test(text[b]))
            b++;
    }
    const n = mark.length;
    if (a >= n && text.slice(a - n, a) === mark && text.slice(b, b + n) === mark)
        return { start: a - n, end: b + n, text: text.slice(a, b), selStart: a - n, selEnd: b - n };
    const inner = text.slice(a, b);
    if (inner.length >= 2 * n && inner.startsWith(mark) && inner.endsWith(mark))
        return { start: a, end: b, text: inner.slice(n, -n), selStart: a, selEnd: b - 2 * n };
    return { start: a, end: b, text: mark + inner + mark, selStart: a + n, selEnd: b + n };
}

const PREFIX = /^([ \t]*)(#{1,6} |[-*+] \[[ xX]\] |[-*+] |\d+[.)] |> )?/;

/// Headings, lists, quotes: sets `prefix` on every touched line ("# ", "- ", "1. ", "- [ ] ",
/// "> "), or takes it off when every line already has it. Numbered lists count up.
function prefixLines(text, selStart, selEnd, prefix) {
    const l = Logic.linesOf(text, selStart, selEnd);
    const lines = l.text.split("\n");
    const kind = p => p === undefined ? "" : /^\d/.test(p) ? "1. " : p.replace(/\[[xX]\]/, "[ ]");
    const all = lines.every(s => kind(s.match(PREFIX)[2]) === kind(prefix));
    let n = 0;
    const out = lines.map(s => {
        const m = s.match(PREFIX);
        const rest = s.slice(m[0].length);
        if (all)
            return m[1] + rest;
        if (s.trim() === "" && lines.length > 1)
            return s;
        n++;
        return m[1] + (/^\d/.test(prefix) ? n + ". " : prefix) + rest;
    }).join("\n");
    const end = l.start + out.length;
    return { start: l.start, end: l.end, text: out, selStart: lines.length > 1 ? l.start : end, selEnd: end };
}

/// The heading level of the line at `pos` (0 for none).
function headingLevel(text, pos) {
    const l = Logic.lineBounds(text, pos);
    const m = text.slice(l.start, l.end).match(/^(#{1,6}) /);
    return m ? m[1].length : 0;
}

/// [text](url) round the selection, with "url" selected to type over.
function link(text, selStart, selEnd) {
    const a = Math.min(selStart, selEnd), b = Math.max(selStart, selEnd);
    const label = text.slice(a, b) || "link";
    const out = "[" + label + "](url)";
    const at = a + label.length + 3;
    return { start: a, end: b, text: out, selStart: at, selEnd: at + 3 };
}

/// A fenced code block round the touched lines (or an empty one).
function codeBlock(text, selStart, selEnd) {
    const l = Logic.linesOf(text, selStart, selEnd);
    const out = "```\n" + l.text + "\n```";
    return { start: l.start, end: l.end, text: out, selStart: l.start + 4, selEnd: l.start + 4 + l.text.length };
}

/// A two-column table to fill in, on its own lines.
function table(text, pos) {
    const l = Logic.lineBounds(text, pos);
    const lead = text.slice(l.start, l.end).trim() === "" ? "" : "\n\n";
    const out = lead + "| Column | Column |\n| --- | --- |\n|  |  |\n";
    const at = l.end + lead.length + 2;
    return { start: l.end, end: l.end, text: out, selStart: at, selEnd: at + 6 };
}

/// A horizontal rule after the current line.
function rule(text, pos) {
    const l = Logic.lineBounds(text, pos);
    const out = "\n\n---\n";
    return { start: l.end, end: l.end, text: out, selStart: l.end + out.length, selEnd: l.end + out.length };
}

/// A checklist item ticked or unticked when the cursor is on it; null when it isn't one.
function toggleCheck(text, pos) {
    const l = Logic.lineBounds(text, pos);
    const line = text.slice(l.start, l.end);
    const m = line.match(/^([ \t]*[-*+] \[)([ xX])(\] )/);
    if (!m)
        return null;
    const at = l.start + m[1].length;
    return { start: at, end: at + 1, text: m[2] === " " ? "x" : " ", selStart: pos, selEnd: pos };
}

/// Links the preview opens when clicked: web pages and mail only, never a local file or
/// another program's address (a note from elsewhere could point at either).
function safeLink(url) {
    return /^(https?:\/\/|mailto:)/i.test(String(url || "").trim());
}

/// The note a preview link made from a [[link]] names ("note:Shopping%20list"), else "".
function noteOf(url) {
    url = String(url || "");
    if (!url.startsWith("note:"))
        return "";
    try {
        return decodeURIComponent(url.slice(5));
    } catch (e) {
        return "";
    }
}

/// [[Title]], [[Title|shown]] and [[Title#part]] as links the preview can follow.
function noteLinks(text) {
    return String(text).replace(/\[\[([^\[\]|#\n]+)(#[^\[\]|\n]*)?(\|([^\[\]\n]+))?\]\]/g,
        (m, title, part, bar, shown) => "[" + (shown || title).trim() + "](note:" + encodeURIComponent(title.trim()) + ")");
}

/// True for a picture address that would be fetched from somewhere else: any scheme but
/// file: and data:, or "//host/…". Paths beside the note are local.
function remotePicture(url) {
    url = String(url || "").trim();
    return url.startsWith("//") || (/^[a-z][a-z0-9+.-]*:/i.test(url) && !/^(file|data):/i.test(url));
}

/// The text the preview shows. Pictures that would come from the network become plain links,
/// so opening a note never contacts a server (which would tell it when and where the note
/// was read). Pictures on this computer stay, and so does anything in a ``` block.
function previewSource(text) {
    text = String(text || "");
    const defs = {};
    text.replace(/^[ \t]{0,3}\[([^\]]+)\]:[ \t]*<?([^\s>]+)>?/gm, (m, label, url) => {
        defs[label.trim().toLowerCase()] = url;
        return m;
    });
    const viaDef = label => remotePicture(defs[String(label).trim().toLowerCase()]);
    const fix = part => part
        .replace(/!\[([^\]]*)\]\(\s*<?([^)\s>]+)>?(\s+("[^"]*"|'[^']*'|\([^)]*\)))?\s*\)/g,
            (m, alt, url) => remotePicture(url) ? "[" + (alt || "picture") + "](" + url + ")" : m)
        .replace(/!\[([^\]]*)\]\[([^\]]*)\]/g,
            (m, alt, label) => viaDef(label || alt) ? "[" + (alt || "picture") + "][" + (label || alt) + "]" : m)
        .replace(/!\[([^\]]+)\](?![\[(])/g, (m, label) => viaDef(label) ? "[" + label + "]" : m)
        .replace(/<img\b[^>]*>/gi, m => {
            const src = /\bsrc\s*=\s*("([^"]*)"|'([^']*)'|([^\s>]+))/i.exec(m);
            const url = src ? (src[2] || src[3] || src[4] || "") : "";
            return remotePicture(url) ? "[picture](" + url + ")" : m;
        });
    let fenced = false;
    return text.split("\n").map(line => {
        if (/^[ \t]{0,3}(```|~~~)/.test(line)) {
            fenced = !fenced;
            return line;
        }
        return fenced ? line : noteLinks(fix(line));
    }).join("\n");
}
