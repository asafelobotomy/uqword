import QtQuick
import QtQuick.Dialogs
import Uqword
import "logic.js" as Logic

// Opening, saving and closing documents; SessionKeeper keeps the session. The documents are
// `docs` (one ListModel row each: uid, path, name, language, encoding, eol, readOnly, modified,
// draft, and stamp and conflict for DiskWatch); their text lives in the editors.
Item {
    id: act
    property var win
    property ListModel docs
    property Repeater editors
    property var disk
    property var session
    /// Files closed this run, newest last, for Reopen closed tab: {path, cursor}.
    property var closed: []

    property var pending: ({})   // uid -> {text, cursor, line} for an editor about to load
    property int uidSeq: 0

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
                                    eol: "LF", readOnly: false, admin: false, rich: false, modified: false, draft: "",
                                    stamp: "", conflict: "", lost: "" }, row));
        win.current = docs.count - 1;
        // The first document after the welcome page can get the row `current` already had, so
        // no change is signalled: put the cursor in the text here as well.
        Qt.callLater(win.toText);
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

    function newDocument(text, language) {
        add({ name: Logic.untitledName(names()), language: language || "" }, text || "");
    }
    /// A new formatted document, saved as .odt.
    function newRichDocument() {
        add({ name: Logic.untitledName(names()), rich: true }, "");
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
                  readOnly: r.readOnly, stamp: r.stamp, rich: r.rich === true, lost: r.lost || "",
                  conflict: r.lost ? "reduced" : "" }, r.text, cursor, line);
            if (App.exists(r.path))
                App.addRecent(r.path);
        }
    }

    function openDialog() {
        const dlg = openDlg.get();
        if (win.doc && win.doc.path)
            dlg.currentFolder = App.toUrl(App.folderOf(win.doc.path));
        dlg.open();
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

    /// A place found in a folder: the file opened (or shown) with the cursor on the words.
    function openAt(path, line, column) {
        openFiles([path], line);
        const at = indexOfPath(path);
        if (at >= 0)
            editorAt(at).goToLine(line, column);
    }
    /// A [[link]] in a note: the note of that name beside it or in the notes folder, made when
    /// there is none yet.
    function openNoteLink(title) {
        const from = win.doc ? win.doc.path : "";
        let path = NoteLinks.find(from, title);
        if (path === "") {
            path = NoteLinks.create(from, title);
            if (path === "")
                return win.say(qsTr("Couldn't make the note “%1”").arg(title));
            win.say(qsTr("New note: %1").arg(title));
        }
        openFiles([path], 0);
    }

    function setLanguage(name) {
        if (win.current >= 0)
            docs.setProperty(win.current, "language", name);
    }

    // ---- saving

    /// Saves document i; `then(ok)` runs after (a new document asks where first).
    function save(i, then) {
        const d = docs.get(i);
        if (!d.path || (d.readOnly && !d.admin))
            return saveAs(i, then);
        if (!disk.safeToSave(i)) {
            if (then) then(false);
            return;
        }
        const ed = editorAt(i);
        if (d.admin) {
            adminThen[d.path] = then || null;
            App.writeFileAsAdmin(d.path, ed.area.text, d.encoding, d.eol);
            return;
        }
        const e = d.rich ? ed.richHelper.save(d.path) : App.writeFile(d.path, ed.area.text, d.encoding, d.eol);
        if (d.rich && e === "")
            App.addRecent(d.path);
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

    /// A system file (read-only for you): edit it here, and saving asks for the admin password.
    function editAsAdmin(i) {
        if (i < 0 || i >= docs.count || !docs.get(i).path || docs.get(i).rich)
            return;
        docs.setProperty(i, "admin", true);
        docs.setProperty(i, "readOnly", false);
        editorAt(i).focusText();
    }
    property var adminThen: ({})
    Connections {
        target: App
        function onAdminSaved(path, error) {
            const i = act.indexOfPath(path), then = act.adminThen[path];
            delete act.adminThen[path];
            if (i < 0)
                return;
            if (error !== "") {
                act.win.say(qsTr("Couldn't save as administrator: %1").arg(error));
            } else {
                act.editorAt(i).area.textDocument.modified = false;
                act.disk.saved(i);
            }
            if (then)
                then(error === "");
        }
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
        const dlg = saveDlg.get();
        dlg.currentFolder = App.toUrl(folder);
        const suggested = d.rich ? Logic.suggestName(ed.plainText(), false).replace(/\.[^.]*$/, "") + ".odt"
                                 : Logic.suggestName(ed.area.text, ed.isMarkdown);
        dlg.selectedFile = App.toUrl(folder + "/" + (d.path ? d.name : suggested));
        dlg.open();
    }
    function savedAs(url) {
        const i = saveAsIndex, then = saveAsThen;
        saveAsIndex = -1;
        saveAsThen = null;
        if (i < 0 || i >= docs.count)
            return;
        let path = App.toPath(url);
        // A formatted document is an .odt (or .html); plain text can't become one by its name.
        if (docs.get(i).rich && !/\.(odt|html?)$/i.test(path))
            path += ".odt";
        if (!docs.get(i).rich && /\.odt$/i.test(path)) {
            win.say(qsTr("Plain text can't be saved as .odt. Use New document (formatted) for that."));
            if (then) then(false);
            return;
        }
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
        docs.setProperty(i, "admin", false);
        docs.setProperty(i, "stamp", "");
        docs.setProperty(i, "conflict", "");
        docs.setProperty(i, "lost", "");   // a copy under a new name: the first file keeps its parts
        const lang = docs.get(i).rich ? "" : App.languageFor(path, ed.area.text.split("\n")[0]);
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
        const dlg = exportDlg.get();
        dlg.format = format;
        const base = (win.doc.name || "Untitled").replace(/\.[^.]*$/, "");
        dlg.selectedFile = App.toUrl((win.doc.path ? App.folderOf(win.doc.path) : App.homeFolder())
                                     + "/" + base + "." + format);
        dlg.open();
    }

    /// Ctrl+P: the desktop's print window, then the pages as Export as PDF lays them out.
    function printDoc() {
        const ed = win.editor;
        if (!ed || printer.busy)
            return;
        if (!printer.print(ed.area.text, ed.isRich ? "rich" : ed.isMarkdown ? "markdown" : "plain", win.doc.name || qsTr("Untitled")))
            win.say(qsTr("A print is already being set up"));
    }
    PrintJob {
        id: printer
        onDone: error => {
            if (error === "")
                act.win.say(qsTr("Sent to the printer"));
            else if (error !== "cancelled")
                act.win.say(qsTr("Not printed: %1").arg(error));
        }
    }

    // ---- closing

    function close(i) {
        if (i < 0 || i >= docs.count)
            return;
        const d = docs.get(i);
        if (d.modified && !(d.readOnly && !d.path)) {
            confirm.get().ask([i], () => remove(i));
            return;
        }
        remove(i);
    }
    function remove(i) {
        const was = win.current;
        const path = docs.get(i).path, ed = editorAt(i);
        if (path)
            closed = closed.filter(c => c.path !== path).concat([{ path: path, cursor: ed ? ed.area.cursorPosition : 0 }]).slice(-20);
        docs.remove(i);
        disk.sync();
        if (path)
            App.closedFile(path);
        if (docs.count === 0)
            win.current = -1;
        else if (was >= docs.count || i < was)
            win.current = Math.max(0, Math.min(was - (i < was ? 1 : 0), docs.count - 1));
        else
            win.current = Math.min(was, docs.count - 1);
        if (session)
            session.touched();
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

    /// "Save changes?" for documents `list`; `done` runs unless the person cancels.
    function askSave(list, done) { confirm.get().ask(list, done); }

    Lazy {
        id: openDlg
        FileDialog {
            title: qsTr("Open")
            fileMode: FileDialog.OpenFiles
            nameFilters: [qsTr("Text and code (*)"), qsTr("Markdown (*.md *.markdown)"), qsTr("Text (*.txt *.log)")]
            onAccepted: act.openFiles(selectedFiles, 0)
        }
    }
    Lazy {
        id: saveDlg
        FileDialog {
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
    }
    Lazy {
        id: exportDlg
        FileDialog {
            property string format: "pdf"
            title: format === "pdf" ? qsTr("Export as PDF") : qsTr("Export as HTML")
            fileMode: FileDialog.SaveFile
            nameFilters: format === "pdf" ? [qsTr("PDF (*.pdf)")] : [qsTr("Web page (*.html)")]
            onAccepted: {
                const ed = act.win.editor;
                const e = App.exportDocument(selectedFile, ed.area.text, ed.isRich ? "rich" : ed.isMarkdown ? "markdown" : "plain",
                                             act.win.doc.name);
                act.win.say(e === "" ? qsTr("Exported %1").arg(App.toPath(selectedFile).split("/").pop())
                                     : qsTr("Couldn't export: %1").arg(e));
            }
        }
    }
    Lazy {
        id: confirm
        ConfirmClose {
            docs: act.docs
            actions: act
        }
    }
}
