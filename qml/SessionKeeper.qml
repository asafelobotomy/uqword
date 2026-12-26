import QtQuick
import Uqword
import "logic.js" as Logic

// What is open between runs, and keeping edits safe. A moment after each edit the session is
// written with every unsaved text (new documents and files' edits alike), so a crash or a
// logout loses nothing: the next start brings that work back. On a normal quit the person has
// already answered "Save changes?", so only what the startup setting keeps is written.
// Auto save (setting `autosave`) saves files when you switch tab or window, or after a pause.
Item {
    id: keeper
    property var win
    property ListModel docs
    property var actions
    property bool quitting: false
    readonly property bool reopen: App.settings.startup !== "blank"
    readonly property string autosave: App.settings.autosave || "off"

    function start() {
        const s = App.loadSession();
        for (const d of (s && s.docs) || []) {
            const unsaved = typeof d.text === "string";
            // A blank start brings back only unsaved work (after a crash or a logout).
            if (!reopen && !unsaved)
                continue;
            if (d.path)
                restoreFile(d, unsaved);
            else
                actions.add({ name: d.title || Logic.untitledName(actions.names()), language: d.language || "",
                              draft: d.draft || "", rich: d.rich === true }, d.text, d.cursor);
        }
        if (docs.count > 0)
            win.current = Math.max(0, Math.min(s.current || 0, docs.count - 1));
        const init = App.takeInitial();
        if (init.files.length > 0)
            actions.openFiles(init.files, init.line);
        if (!reopen && docs.count === 0)
            actions.newDocument();
    }

    /// A file from the last run, with the edits it had when uQword stopped, if any.
    function restoreFile(d, unsaved) {
        if (!App.exists(d.path)) {
            if (unsaved)
                actions.add({ path: d.path, name: d.path.split("/").pop(), language: d.language || "",
                              draft: d.draft || "x", conflict: "gone", rich: d.rich === true }, d.text, d.cursor);
            return;
        }
        if (!unsaved)
            return actions.openFiles([d.path], 0, d.cursor || 0, true);
        const r = App.readFile(d.path, false);
        if (r.error || r.binary)
            return;
        const same = r.text === d.text;
        actions.add({ path: r.path, name: r.name, language: r.language, encoding: r.encoding, eol: r.eol,
                      readOnly: r.readOnly, stamp: r.stamp, draft: same ? "" : (d.draft || "x"), rich: r.rich === true,
                      lost: r.lost || "", conflict: same ? (r.lost ? "reduced" : "") : "recovered" }, d.text, d.cursor);
    }

    /// `clean`: a normal quit, after "Save changes?" was answered.
    function write(clean) {
        const out = [];
        for (let i = 0; i < docs.count; ++i) {
            const d = docs.get(i), ed = actions.editorAt(i);
            if (!ed || (clean && !reopen))
                continue;
            const row = { cursor: ed.area.cursorPosition, language: d.language };
            if (d.rich)
                row.rich = true;
            if (d.path) {
                row.path = d.path;
                if (!clean && ed.area.textDocument.modified)
                    Object.assign(row, { text: ed.area.text, draft: d.draft });
            } else if (ed.area.length > 0) {
                Object.assign(row, { text: ed.area.text, title: d.name, draft: d.draft });
            } else {
                continue;
            }
            out.push(row);
        }
        App.saveSession(out, Math.max(0, win.current));
    }

    function quit(event) {
        if (quitting)
            return;
        if (autosave !== "off")
            saveFiles();
        const ask = [];
        for (let i = 0; i < docs.count; ++i) {
            const d = docs.get(i);
            if (d.modified && (d.path !== "" || !reopen))
                ask.push(i);
        }
        write(false);
        if (ask.length === 0)
            return write(true);
        event.accepted = false;
        actions.askSave(ask, () => {
            quitting = true;
            write(true);
            Qt.quit();
        });
    }

    /// Auto save: every file with unsaved edits that can be saved without asking anything.
    function saveFiles() {
        for (let i = 0; i < docs.count; ++i) {
            const d = docs.get(i);
            if (d.modified && d.path && !d.readOnly && d.conflict === "" && d.lost === "")
                actions.save(i);
        }
    }

    /// After each edit.
    function touched() {
        saveSoon.restart();
        if (autosave === "pause")
            pause.restart();
    }

    Timer {
        id: saveSoon
        interval: 2500
        onTriggered: keeper.write(false)
    }
    Timer {
        id: pause
        interval: 2000
        onTriggered: keeper.saveFiles()
    }
    Connections {
        target: keeper.win
        enabled: keeper.autosave !== "off"
        function onActiveChanged() { if (!keeper.win.active) keeper.saveFiles(); }
        function onCurrentChanged() { keeper.saveFiles(); }
    }
}
