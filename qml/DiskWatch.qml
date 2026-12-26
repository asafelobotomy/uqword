import QtQuick
import Uqword

// Files changed by something else while open. An untouched document reloads quietly; one with
// edits gets a bar (DiskBar) to reload or keep its text, and saving over the newer file waits
// for that choice. Each document keeps the file's stamp from when it was read or saved.
Item {
    id: watch
    property var win
    property ListModel docs
    property var actions

    /// Watch exactly the open files.
    function sync() {
        const paths = [];
        for (let i = 0; i < docs.count; ++i)
            if (docs.get(i).path)
                paths.push(docs.get(i).path);
        App.watchFiles(paths);
    }

    function check(i) {
        if (i < 0 || i >= docs.count)
            return;
        const d = docs.get(i);
        if (!d.path || d.stamp === "")
            return;
        const now = App.stamp(d.path);
        if (now === d.stamp)
            return;
        if (now === "") {
            // Gone (or being replaced): look again in a moment before saying so.
            goneSoon.paths = goneSoon.paths.concat([d.path]);
            goneSoon.restart();
            return;
        }
        const ed = actions.editorAt(i);
        if (ed && !ed.area.textDocument.modified)
            reload(i, true);
        else
            docs.setProperty(i, "conflict", "changed");
    }
    function checkAll() {
        for (let i = 0; i < docs.count; ++i)
            check(i);
    }

    /// Reads the file again into document i, keeping the cursor near where it was.
    function reload(i, quiet) {
        const d = docs.get(i), ed = actions.editorAt(i);
        const r = App.readFile(d.path, false);
        if (r.error || r.binary)
            return win.say(r.error || qsTr("%1 is no longer text").arg(d.name));
        const cursor = ed.area.cursorPosition;
        ed.load(r.text);
        ed.area.cursorPosition = Math.min(cursor, ed.area.length);
        docs.setProperty(i, "stamp", r.stamp);
        docs.setProperty(i, "encoding", r.encoding);
        docs.setProperty(i, "eol", r.eol);
        docs.setProperty(i, "lost", r.lost || "");
        docs.setProperty(i, "conflict", r.lost ? "reduced" : "");
        if (quiet)
            win.say(qsTr("%1 changed on disk and was reloaded").arg(d.name));
    }
    /// Keeps the text in uQword: the next save writes it over the file on disk.
    function keep(i) {
        docs.setProperty(i, "stamp", App.stamp(docs.get(i).path));
        docs.setProperty(i, "conflict", "");
        actions.editorAt(i).area.textDocument.modified = true;
    }
    /// Saving over a file with parts uQword can't keep was chosen: the bar goes and saves go on.
    function accept(i) {
        docs.setProperty(i, "lost", "");
        docs.setProperty(i, "conflict", "");
    }
    /// Before a save: false (and the bar shown) when the file changed since it was read, or
    /// when it has parts that the save would remove and that hasn't been agreed to yet.
    function safeToSave(i) {
        const d = docs.get(i);
        if (d.path && d.lost !== "") {
            docs.setProperty(i, "conflict", "reduced");
            win.say(qsTr("Not saved: saving would remove parts of %1. Choose in the bar above the text.").arg(d.name));
            return false;
        }
        if (!d.path || d.stamp === "" || d.conflict === "gone")
            return true;
        const now = App.stamp(d.path);
        if (now === "" || now === d.stamp)
            return true;
        docs.setProperty(i, "conflict", "changed");
        win.say(qsTr("%1 changed on disk: reload it or keep yours first").arg(d.name));
        return false;
    }
    function saved(i) {
        docs.setProperty(i, "stamp", App.stamp(docs.get(i).path));
        docs.setProperty(i, "conflict", "");
        sync();
    }

    Timer {
        id: goneSoon
        property var paths: []
        interval: 400
        onTriggered: {
            for (const p of paths) {
                const i = watch.actions.indexOfPath(p);
                if (i < 0)
                    continue;
                if (App.stamp(p) !== "") {
                    watch.check(i);
                } else if (watch.docs.get(i).conflict !== "gone") {
                    watch.docs.setProperty(i, "conflict", "gone");
                    watch.docs.setProperty(i, "stamp", "");
                    watch.actions.editorAt(i).area.textDocument.modified = true;
                }
            }
            paths = [];
            watch.sync();
        }
    }
    Connections {
        target: App
        function onDiskChanged(path) { watch.check(watch.actions.indexOfPath(path)); }
    }
    Connections {
        target: watch.win
        function onActiveChanged() { if (watch.win.active) watch.checkAll(); }
    }
}
