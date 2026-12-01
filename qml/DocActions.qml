import QtQuick
import QtQuick.Dialogs
import Uqword
import "logic.js" as Logic

// Opening, saving and closing documents, and the session. The documents are `docs` (one
// ListModel row each: uid, path, name, language, encoding, eol, readOnly, modified, draft, and
// stamp and conflict for DiskWatch); their text lives in the editors.
Item {
    id: act
    property var win
    property ListModel docs
    property Repeater editors
    property var disk
    /// Files closed this run, newest last, for Reopen closed tab: {path, cursor}.
    property var closed: []

    property var pending: ({})   // uid -> {text, cursor, line} for an editor about to load
    property int uidSeq: 0
    property bool quitting: false

    function editorAt(i) { return editors.itemAt(i); }
    function indexOfPath(path) {
        for (let i = 0; i < docs.count; ++i)
            if (docs.get(i).path === path)
                return i;
        return -1;
    }
    function names() {
        const out = [];
        for (let i = 0; i < docs.count; ++i)
            out.push(docs.get(i).name);
        return out;
    }

    function add(row, text, cursor, line) {
        const uid = "d" + (++uidSeq);
        pending[uid] = { text: text || "", cursor: cursor || 0, line: line || 0 };
        docs.append(Object.assign({ uid: uid, path: "", name: "", language: "", encoding: "UTF-8",
                                    eol: "LF", readOnly: false, modified: false, draft: "",
                                    stamp: "", conflict: "" }, row));
        win.current = docs.count - 1;
        disk.sync();
        return docs.count - 1;
    }

    /// Called by each editor once it exists: loads its text.
    function attach(ed) {
        const p = pending[ed.uid];
        if (!p)
            return;
        delete pending[ed.uid];
        ed.load(p.text);
        if (p.line > 0)
            ed.goToLine(p.line, 0);
        else if (p.cursor > 0)
            ed.area.cursorPosition = Math.min(p.cursor, ed.area.length);
        // A draft brought back from the last session is unsaved work: show it as such.
        if (ed.index < docs.count && docs.get(ed.index).draft !== "" && p.text !== "")
            ed.area.textDocument.modified = true;
    }

    function start() {
        const s = App.loadSession();
        for (const d of (s && s.docs) || []) {
            if (d.path) {
                if (App.exists(d.path))
                    openFiles([d.path], 0, d.cursor || 0, true);
            } else {
                add({ name: d.title || Logic.untitledName(names()), language: d.language || "",
                      draft: d.draft || "" }, d.text, d.cursor);
            }
        }
        if (docs.count > 0)
            win.current = Math.max(0, Math.min(s.current || 0, docs.count - 1));
        const init = App.takeInitial();
        if (init.files.length > 0)
            openFiles(init.files, init.line);
    }

    function newDocument(text, language) {
        add({ name: Logic.untitledName(names()), language: language || "" }, text || "");
    }

    function openFiles(files, line, cursor, quiet) {
        for (const f of files) {
            const path = App.toPath(f);
            const at = indexOfPath(path);
            if (at >= 0) {
                win.current = at;
                if (line > 0)
                    editorAt(at).goToLine(line, 0);
                continue;
            }
            let r = App.readFile(path, false);
            if (r.binary) {
                if (quiet)
                    continue;
                win.say(qsTr("%1 looks like a binary file; it isn't opened").arg(r.name));
                continue;
            }
            if (r.error) {
                if (!quiet)
                    win.say(r.error);
                continue;
            }
            add({ path: r.path, name: r.name, language: r.language, encoding: r.encoding, eol: r.eol,
                  readOnly: r.readOnly, stamp: r.stamp }, r.text, cursor, line);
            if (App.exists(r.path))
                App.addRecent(r.path);
        }
    }

    function openDialog() {
        openDlg.currentFolder = win.doc && win.doc.path ? App.toUrl(App.folderOf(win.doc.path)) : openDlg.currentFolder;
        openDlg.open();
    }

    function newNote(title) {
        const path = App.newNote(title || qsTr("New note"));
        if (path === "")
            return win.say(qsTr("Couldn't make a note in %1").arg(App.notesFolder));
        openFiles([path], 0);
        const ed = editorAt(win.current);
        if (ed)
            ed.area.cursorPosition = ed.area.length;
    }

    function setLanguage(name) {
        if (win.current >= 0)
            docs.setProperty(win.current, "language", name);
    }

    // ---- saving

    /// Saves document i; `then(ok)` runs after (a new document asks where first).
    function save(i, then) {
        const d = docs.get(i);
        if (!d.path || d.readOnly)
            return saveAs(i, then);
        if (!disk.safeToSave(i)) {
            if (then) then(false);
            return;
        }
        const ed = editorAt(i);
        const e = App.writeFile(d.path, ed.area.text, d.encoding, d.eol);
        if (e !== "") {
            win.say(qsTr("Couldn't save: %1").arg(e));
            if (then) then(false);
            return;
        }
        ed.area.textDocument.modified = false;
        docs.setProperty(i, "draft", "");
        disk.saved(i);
        if (then) then(true);
    }

    property int saveAsIndex: -1
    property var saveAsThen: null
    function saveAs(i, then) {
        const d = docs.get(i);
        saveAsIndex = i;
        saveAsThen = then || null;
        const ed = editorAt(i);
        const folder = d.path ? App.folderOf(d.path)
                              : (ed.isMarkdown ? App.toPath(App.notesFolder) : App.homeFolder());
        saveDlg.currentFolder = App.toUrl(folder);
        saveDlg.selectedFile = App.toUrl(folder + "/" + (d.path ? d.name : Logic.suggestName(ed.area.text, ed.isMarkdown)));
        saveDlg.open();
    }
    function savedAs(url) {
        const i = saveAsIndex, then = saveAsThen;
        saveAsIndex = -1;
        saveAsThen = null;
        if (i < 0 || i >= docs.count)
            return;
        const path = App.toPath(url);
        const other = indexOfPath(path);
        if (other >= 0 && other !== i) {
            win.say(qsTr("%1 is open in another tab").arg(docs.get(other).name));
            if (then) then(false);
            return;
        }
        const ed = editorAt(i);
        docs.setProperty(i, "path", path);
        docs.setProperty(i, "name", path.split("/").pop());
        docs.setProperty(i, "readOnly", false);
        docs.setProperty(i, "stamp", "");
        docs.setProperty(i, "conflict", "");
        const lang = App.languageFor(path, ed.area.text.split("\n")[0]);
        if (lang !== "" || docs.get(i).language === "")
            docs.setProperty(i, "language", lang);
        save(i, then);
    }

    function saveAll() {
        for (let i = 0; i < docs.count; ++i)
            if (docs.get(i).modified && docs.get(i).path)
                save(i);
    }

    function exportDoc(format) {
        if (!win.editor)
            return;
        exportDlg.format = format;
        const base = (win.doc.name || "Untitled").replace(/\.[^.]*$/, "");
        exportDlg.selectedFile = App.toUrl((win.doc.path ? App.folderOf(win.doc.path) : App.homeFolder())
                                           + "/" + base + "." + format);
        exportDlg.open();
    }

    // ---- closing

    function close(i) {
        if (i < 0 || i >= docs.count)
            return;
        const d = docs.get(i);
        if (d.modified && !(d.readOnly && !d.path)) {
            confirm.ask([i], () => remove(i));
            return;
        }
        remove(i);
    }
    function remove(i) {
        const was = win.current;
        const d = docs.get(i), ed = editorAt(i);
        if (d.path)
            closed = closed.filter(c => c.path !== d.path).concat([{ path: d.path, cursor: ed ? ed.area.cursorPosition : 0 }]).slice(-20);
        docs.remove(i);
        disk.sync();
        if (docs.count === 0)
            win.current = -1;
        else if (was >= docs.count || i < was)
            win.current = Math.max(0, Math.min(was - (i < was ? 1 : 0), docs.count - 1));
        else
            win.current = Math.min(was, docs.count - 1);
        saveSoon.restart();
    }

    /// Opens the file closed last (Ctrl+Shift+T), where its cursor was.
    function reopenClosed() {
        while (closed.length > 0) {
            const c = closed[closed.length - 1];
            closed = closed.slice(0, -1);
            if (App.exists(c.path))
                return openFiles([c.path], 0, c.cursor);
        }
        win.say(qsTr("No closed tabs to reopen"));
    }

    function quit(event) {
        if (quitting)
            return;
        const keepDrafts = App.settings.restore_session === true;
        const ask = [];
        for (let i = 0; i < docs.count; ++i) {
            const d = docs.get(i);
            if (d.modified && (d.path !== "" || !keepDrafts))
                ask.push(i);
        }
        writeSession();
        if (ask.length === 0)
            return;
        event.accepted = false;
        confirm.ask(ask, () => {
            quitting = true;
            writeSession();
            Qt.quit();
        });
    }

    function writeSession() {
        const out = [];
        for (let i = 0; i < docs.count; ++i) {
            const d = docs.get(i), ed = editorAt(i);
            if (!ed)
                continue;
            const row = { cursor: ed.area.cursorPosition, language: d.language };
            if (d.path)
                row.path = d.path;
            else if (ed.area.length > 0)
                Object.assign(row, { text: ed.area.text, title: d.name, draft: d.draft });
            else
                continue;
            out.push(row);
        }
        App.saveSession(out, Math.max(0, win.current));
    }

    /// Edits keep new documents safe: the session (with drafts) is written a moment later.
    function touched() { saveSoon.restart(); }
    Timer {
        id: saveSoon
        interval: 2500
        onTriggered: act.writeSession()
    }

    FileDialog {
        id: openDlg
        title: qsTr("Open")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Text and code (*)"), qsTr("Markdown (*.md *.markdown)"), qsTr("Text (*.txt *.log)")]
        onAccepted: act.openFiles(selectedFiles, 0)
    }
    FileDialog {
        id: saveDlg
        title: qsTr("Save as")
        fileMode: FileDialog.SaveFile
        onAccepted: act.savedAs(selectedFile)
        onRejected: {
            const then = act.saveAsThen;
            act.saveAsIndex = -1;
            act.saveAsThen = null;
            if (then) then(false);
        }
    }
    FileDialog {
        id: exportDlg
        property string format: "pdf"
        title: format === "pdf" ? qsTr("Export as PDF") : qsTr("Export as HTML")
        fileMode: FileDialog.SaveFile
        nameFilters: format === "pdf" ? [qsTr("PDF (*.pdf)")] : [qsTr("Web page (*.html)")]
        onAccepted: {
            const e = App.exportDocument(selectedFile, act.win.editor.area.text, act.win.editor.isMarkdown,
                                         act.win.doc.name);
            act.win.say(e === "" ? qsTr("Exported %1").arg(App.toPath(selectedFile).split("/").pop())
                                 : qsTr("Couldn't export: %1").arg(e));
        }
    }
    ConfirmClose {
        id: confirm
        docs: act.docs
        actions: act
    }
}
