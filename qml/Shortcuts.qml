import QtQuick
import Uqword
import "logic.js" as Logic
import "markdown.js" as Md
import "lines.js" as Lines

// The window's keys. Editing keys that act on lines (comment, duplicate, move) and Markdown
// formatting go through the current editor's `apply`, so each is one undo step.
Item {
    id: keys
    property var win
    property var actions
    readonly property var ed: win.editor
    readonly property bool canEdit: ed !== null && !ed.readOnly
    /// nano keys (setting `keys`) use Ctrl+O, W, U, K, G and / themselves (ModalKeys.qml).
    readonly property bool nano: App.settings.keys === "nano"

    function edit(f) {
        if (!canEdit || ed.isRich)
            return;
        const a = ed.area;
        ed.apply(f(a.text, a.selectionStart, a.selectionEnd, a.cursorPosition));
    }
    /// Bold, italic, underline: formatting in a rich document, Markdown marks in a note.
    function style(what, markdown) {
        if (ed && ed.isRich)
            ed.richHelper.toggle(ed.area.selectionStart, ed.area.selectionEnd, what);
        else if (markdown)
            md(markdown);
    }
    function md(f) {
        if (ed && ed.isMarkdown)
            edit(f);
    }

    Shortcut { sequences: [StandardKey.New]; onActivated: keys.actions.newDocument() }
    Shortcut { sequences: [StandardKey.Open]; enabled: !keys.nano; onActivated: keys.actions.openDialog() }
    Shortcut { sequences: [StandardKey.Save]; enabled: keys.ed !== null; onActivated: keys.actions.save(keys.win.current) }
    Shortcut { sequences: ["Ctrl+Shift+S"]; enabled: keys.ed !== null; onActivated: keys.actions.saveAs(keys.win.current) }
    Shortcut { sequences: ["Ctrl+Alt+S"]; onActivated: keys.actions.saveAll() }
    // nano moves up a line with Ctrl+P; there Print is in the menu.
    Shortcut { sequences: [StandardKey.Print]; enabled: keys.ed !== null && !keys.nano; onActivated: keys.actions.printDoc() }
    Shortcut { sequences: keys.nano ? ["Ctrl+F4"] : ["Ctrl+W", "Ctrl+F4"]; enabled: keys.ed !== null; onActivated: keys.actions.close(keys.win.current) }
    Shortcut { sequences: [StandardKey.Quit]; onActivated: keys.win.close() }
    Shortcut {
        sequences: ["Ctrl+Tab", "Ctrl+PgDown"]
        enabled: keys.win.current >= 0
        onActivated: keys.win.current = (keys.win.current + 1) % keys.actions.docs.count
    }
    Shortcut {
        sequences: ["Ctrl+Shift+Tab", "Ctrl+PgUp"]
        enabled: keys.win.current >= 0
        onActivated: keys.win.current = (keys.win.current - 1 + keys.actions.docs.count) % keys.actions.docs.count
    }
    Shortcut { sequences: [StandardKey.Find]; onActivated: keys.win.find(false) }
    Shortcut { sequences: ["Ctrl+H", StandardKey.Replace]; onActivated: keys.win.find(true) }
    Shortcut { sequences: [StandardKey.FindNext, "F3"]; onActivated: keys.win.findAgain(false) }
    Shortcut { sequences: [StandardKey.FindPrevious, "Shift+F3"]; onActivated: keys.win.findAgain(true) }
    Shortcut { sequences: ["Ctrl+Shift+F"]; onActivated: keys.win.findInFolder() }
    Shortcut { sequences: ["Alt+Return"]; enabled: keys.ed !== null && keys.ed.isMarkdown; onActivated: keys.ed.followLink() }
    Shortcut { sequences: ["Ctrl+G"]; enabled: !keys.nano; onActivated: keys.win.goToLine() }
    // nano's own: M-G (Ctrl+G is nano's help)
    Shortcut { sequences: ["Alt+G"]; enabled: keys.nano; onActivated: keys.win.goToLine() }
    Shortcut { sequences: ["Ctrl+Shift+L"]; onActivated: keys.win.pickLanguage() }
    // Tab writes in the text, so F6 is the way to the buttons (and back; Esc too).
    Shortcut { sequences: ["F6"]; onActivated: keys.win.switchArea() }
    Shortcut { sequences: ["Ctrl+Shift+N"]; onActivated: keys.win.toggleNotes() }
    Shortcut { sequences: [StandardKey.ZoomIn, "Ctrl+="]; onActivated: keys.win.zoom = Math.min(3, keys.win.zoom + 0.1) }
    Shortcut { sequences: [StandardKey.ZoomOut]; onActivated: keys.win.zoom = Math.max(0.5, keys.win.zoom - 0.1) }
    Shortcut { sequences: ["Ctrl+0"]; onActivated: keys.win.zoom = 1 }
    Shortcut { sequences: ["Ctrl+,"]; onActivated: keys.win.openSettings() }
    Shortcut { sequences: ["F1"]; onActivated: keys.win.showKeys() }
    Shortcut { sequences: ["Ctrl+."]; enabled: keys.ed !== null; onActivated: keys.ed.spell.offerAtCursor() }
    Shortcut { sequences: ["Ctrl+Shift+D"]; enabled: keys.canEdit && !keys.ed.isRich; onActivated: keys.ed.cursors.next() }
    Shortcut { sequences: ["Ctrl+Alt+Down"]; enabled: keys.canEdit && !keys.ed.isRich; onActivated: keys.ed.cursors.line(1) }
    Shortcut { sequences: ["Ctrl+Alt+Up"]; enabled: keys.canEdit && !keys.ed.isRich; onActivated: keys.ed.cursors.line(-1) }
    Shortcut { sequences: ["F7"]; enabled: keys.ed !== null; onActivated: keys.ed.spell.next() }

    Shortcut {
        sequences: ["Ctrl+/"]
        enabled: keys.canEdit && !keys.nano
        onActivated: {
            const m = App.commentMarkers(keys.ed.language);
            keys.edit((t, s, e) => Logic.toggleComment(t, s, e, m.line || ""));
        }
    }
    Shortcut { sequences: ["Ctrl+D"]; enabled: keys.canEdit; onActivated: keys.edit(Logic.duplicateLines) }
    Shortcut { sequences: ["Ctrl+Shift+K"]; enabled: keys.canEdit; onActivated: keys.edit(Logic.deleteLines) }
    Shortcut { sequences: ["Alt+Up"]; enabled: keys.canEdit; onActivated: keys.edit((t, s, e) => Logic.moveLines(t, s, e, -1)) }
    Shortcut { sequences: ["Ctrl+U"]; enabled: keys.canEdit && !keys.nano && !keys.ed.isRich; onActivated: keys.edit((t, s, e) => Lines.changeCase(t, s, e, "upper")) }
    Shortcut { sequences: ["Ctrl+Shift+U"]; enabled: keys.canEdit; onActivated: keys.edit((t, s, e) => Lines.changeCase(t, s, e, "lower")) }
    Shortcut { sequences: ["F9"]; enabled: keys.canEdit; onActivated: keys.edit((t, s, e) => Lines.sortLines(t, s, e, false)) }
    Shortcut { sequences: ["Ctrl+Shift+T"]; onActivated: keys.actions.reopenClosed() }
    Shortcut { sequences: ["Alt+Down"]; enabled: keys.canEdit; onActivated: keys.edit((t, s, e) => Logic.moveLines(t, s, e, 1)) }

    Shortcut { sequences: [StandardKey.Bold]; enabled: keys.canEdit; onActivated: keys.style("bold", (t, s, e) => Md.wrap(t, s, e, "**")) }
    Shortcut { sequences: [StandardKey.Italic]; enabled: keys.canEdit; onActivated: keys.style("italic", (t, s, e) => Md.wrap(t, s, e, "*")) }
    Shortcut { sequences: [StandardKey.Underline]; enabled: keys.canEdit && keys.ed.isRich; onActivated: keys.style("underline", null) }
    Shortcut { sequences: ["Ctrl+K"]; enabled: keys.canEdit && !keys.nano; onActivated: keys.md(Md.link) }
    Shortcut { sequences: ["Ctrl+Return"]; enabled: keys.canEdit; onActivated: keys.md((t, s, e, p) => Md.toggleCheck(t, p)) }
    Shortcut { sequences: ["Ctrl+1"]; enabled: keys.canEdit; onActivated: keys.md((t, s, e) => Md.prefixLines(t, s, e, "# ")) }
    Shortcut { sequences: ["Ctrl+2"]; enabled: keys.canEdit; onActivated: keys.md((t, s, e) => Md.prefixLines(t, s, e, "## ")) }
    Shortcut { sequences: ["Ctrl+3"]; enabled: keys.canEdit; onActivated: keys.md((t, s, e) => Md.prefixLines(t, s, e, "### ")) }
}
