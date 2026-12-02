.pragma library
.import "uq-page.js" as UqPage
// Pure helpers for uQword's uQ Settings page: no Qt calls, so tests/uq/logic.test.mjs runs them
// with Node.

/// The choices the page offers, in the order it lists them: what `uqword config set` takes and
/// what the person reads.
var WRAP = ["auto", "on", "off"];
var WRAP_LABELS = ["Prose only (text and Markdown)", "Always", "Never"];
var INDENT = ["spaces", "tabs"];
var INDENT_LABELS = ["Spaces", "A tab"];
var TAB_WIDTHS = ["2", "4", "8"];
var KEYS = ["standard", "vim", "nano"];
var KEYS_LABELS = ["Standard", "Vim", "nano"];
var AUTOSAVE = ["off", "leave", "pause"];
var AUTOSAVE_LABELS = ["Never", "When you switch tab or window", "After a pause in typing"];
var STARTUP = ["previous", "blank"];
var STARTUP_LABELS = ["Reopen what was open", "Start with a blank page"];

/// `uqword config show --json` -> {ok, values: {key: value}}, or {ok:false, error}.
function parseConfig(result) {
    if (!result || result.error)
        return { ok: false, error: (result && result.error) || "No answer from uQword" };
    const out = result.output;
    if (!UqPage.isObject(out) || !Array.isArray(out.settings))
        return { ok: false, error: "uQword gave an answer this page doesn't understand" };
    const values = {};
    for (const s of out.settings)
        if (UqPage.isObject(s) && typeof s.key === "string")
            values[s.key] = s.value;
    return { ok: true, values: values };
}

/// `uqword default status --json` -> {ok, isDefault, summary}.
function parseDefault(result) {
    if (!result || result.error || !UqPage.isObject(result.output))
        return { ok: false, error: (result && result.error) || "No answer from uQword" };
    const o = result.output;
    const name = id => !id ? "nothing" : id === o.desktop_id ? "uQword" : prettyApp(id);
    let summary;
    if (o.default)
        summary = "uQword opens your text, code and Markdown files.";
    else if (o.ours > 0)
        summary = "uQword opens " + o.ours + " of " + o.types + " kinds of file. Text opens in "
            + name(o.text) + ", Markdown in " + name(o.markdown) + ".";
    else
        summary = "Text opens in " + name(o.text) + ", Markdown in " + name(o.markdown) + ".";
    return { ok: true, isDefault: o.default === true, summary: summary };
}

/// "org.kde.kwrite.desktop" -> "KWrite", "code.desktop" -> "VS Code", "foo.bar.baz.desktop" -> "baz".
function prettyApp(id) {
    const s = String(id || "").replace(/\.desktop$/, "");
    const known = { "org.kde.kwrite": "KWrite", "org.kde.kate": "Kate", "org.kde.marknote": "Marknote",
                    "org.gnome.TextEditor": "Text Editor", "org.gnome.gedit": "gedit",
                    code: "VS Code", "code-oss": "Code - OSS", codium: "VSCodium",
                    "org.xfce.mousepad": "Mousepad", "nvim": "Neovim", "vim": "Vim" };
    if (known[s])
        return known[s];
    const parts = s.split(".");
    return parts[parts.length - 1] || s;
}

/// The argument `uqword config set` gets for a switch.
function boolArg(on) {
    return on ? "true" : "false";
}

/// The index of `value` in `list`, or 0 when it isn't there (the first choice is the default).
function indexOf(list, value) {
    return Math.max(0, list.indexOf(String(value)));
}

/// A typed folder: "~/Notes" or "/data/notes"; null when it isn't one the page may send.
function cleanFolder(text) {
    const t = String(text || "").trim().replace(/\/+$/, "");
    if (t === "~")
        return null;
    return /^~?\/[A-Za-z0-9 ._+@'()\/-]{0,300}$/.test(t) && !/(^|\/)\.\.(\/|$)/.test(t) ? t : null;
}

/// The first line of what a failed change said, for the row under it.
function failure(result) {
    if (!result)
        return "No answer from uQword";
    if (UqPage.isCancelled(result))
        return "";
    const e = String(result.error || "");
    const m = e.match(/uqword: (.*)/);
    return UqPage.clip((m ? m[1] : e).split("\n")[0]);
}

/// `uqword notes --json` -> "3 notes in ~/Documents/Notes. Newest: Groceries."
function notesSummary(result, folder) {
    if (!result || result.error || !UqPage.isObject(result.output))
        return "";
    const notes = Array.isArray(result.output.notes) ? result.output.notes : [];
    if (notes.length === 0)
        return "No notes in " + folder + " yet. New notes from uQword's Notes panel go there.";
    const newest = UqPage.clip(notes[0].title || notes[0].name || "", 60);
    return UqPage.plural(notes.length, "note", "notes") + " in " + folder + ". Newest: " + newest + ".";
}
