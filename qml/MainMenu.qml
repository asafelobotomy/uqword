import QtQuick
import QtQuick.Controls
import Uqword
import "lines.js" as Lines

// The ☰ menu: files, export, line tools, view switches, and the way to settings. Its own
// window (popupType), so a short window doesn't cut it off; submenus are windows too and
// don't inherit the theme by themselves, so each sets the palette and font again.
Menu {
    id: menu
    delegate: UqMenuItem {}
    property var win
    property var actions
    readonly property var ed: win.editor
    readonly property bool canEdit: ed !== null && !ed.readOnly
    width: 270
    popupType: Popup.Window

    /// One line tool on the current editor, as one undo step.
    function lines(f) {
        if (!canEdit)
            return;
        const a = ed.area;
        if (!ed.apply(f(a.text, a.selectionStart, a.selectionEnd)))
            win.say(qsTr("Nothing to change"));
    }

    UqMenuItem { text: qsTr("New"); onTriggered: menu.actions.newDocument() }
    UqMenuItem { text: qsTr("New document (formatted)"); onTriggered: menu.actions.newRichDocument() }
    UqMenuItem { text: qsTr("New note"); onTriggered: menu.actions.newNote("") }
    UqMenuItem { text: qsTr("Open…"); onTriggered: menu.actions.openDialog() }
    Menu {
        id: recentMenu
        delegate: UqMenuItem {}
        title: qsTr("Open recent")
        palette: menu.palette
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize
        width: 320
        enabled: App.recent.length > 0
        Repeater {
            model: App.recent
            delegate: UqMenuItem {
                required property string modelData
                text: modelData.replace(App.homeFolder(), "~")
                onTriggered: menu.actions.openFiles([modelData], 0)
            }
        }
        MenuSeparator {}
        UqMenuItem { text: qsTr("Clear the list"); onTriggered: App.clearRecent() }
    }
    MenuSeparator {}
    UqMenuItem { text: qsTr("Save"); enabled: menu.ed !== null; onTriggered: menu.actions.save(menu.win.current) }
    UqMenuItem { text: qsTr("Save as…"); enabled: menu.ed !== null; onTriggered: menu.actions.saveAs(menu.win.current) }
    UqMenuItem { text: qsTr("Save all"); onTriggered: menu.actions.saveAll() }
    Menu {
        delegate: UqMenuItem {}
        title: qsTr("Export")
        palette: menu.palette
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize
        enabled: menu.ed !== null
        UqMenuItem { text: qsTr("As PDF…"); onTriggered: menu.actions.exportDoc("pdf") }
        UqMenuItem {
            text: qsTr("As a web page…")
            enabled: menu.ed !== null && (menu.ed.isMarkdown || menu.ed.isRich)
            onTriggered: menu.actions.exportDoc("html")
        }
    }
    UqMenuItem { text: qsTr("Print…"); enabled: menu.ed !== null; onTriggered: menu.actions.printDoc() }
    MenuSeparator {}
    UqMenuItem { text: qsTr("Find and replace…"); enabled: menu.ed !== null; onTriggered: menu.win.find(true) }
    UqMenuItem { text: qsTr("Find in folder…"); onTriggered: menu.win.findInFolder() }
    UqMenuItem { text: qsTr("Go to line…"); enabled: menu.ed !== null; onTriggered: menu.win.goToLine() }
    UqMenuItem { text: qsTr("Language…"); enabled: menu.ed !== null; onTriggered: menu.win.pickLanguage() }
    Menu {
        delegate: UqMenuItem {}
        title: qsTr("Lines")
        palette: menu.palette
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize
        enabled: menu.canEdit
        width: 270
        UqMenuItem { text: qsTr("Sort A to Z (F9)"); onTriggered: menu.lines((t, s, e) => Lines.sortLines(t, s, e, false)) }
        UqMenuItem { text: qsTr("Sort Z to A"); onTriggered: menu.lines((t, s, e) => Lines.sortLines(t, s, e, true)) }
        UqMenuItem { text: qsTr("Remove duplicate lines"); onTriggered: menu.lines(Lines.uniqueLines) }
        UqMenuItem { text: qsTr("Remove blank lines"); onTriggered: menu.lines(Lines.dropBlankLines) }
        UqMenuItem { text: qsTr("Remove spaces at line ends"); onTriggered: menu.lines(Lines.trimLines) }
        MenuSeparator {}
        UqMenuItem { text: qsTr("UPPER CASE (Ctrl+U)"); onTriggered: menu.lines((t, s, e) => Lines.changeCase(t, s, e, "upper")) }
        UqMenuItem { text: qsTr("lower case (Ctrl+Shift+U)"); onTriggered: menu.lines((t, s, e) => Lines.changeCase(t, s, e, "lower")) }
        UqMenuItem { text: qsTr("Title Case"); onTriggered: menu.lines((t, s, e) => Lines.changeCase(t, s, e, "title")) }
    }
    Menu {
        delegate: UqMenuItem {}
        title: qsTr("View")
        palette: menu.palette
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize
        width: 270
        UqMenuItem {
            text: qsTr("Wrap long lines")
            checkable: true
            checked: menu.ed !== null && menu.ed.wrapping
            onTriggered: App.setSetting("word_wrap", checked ? "on" : "off")
        }
        UqMenuItem {
            text: qsTr("Line numbers")
            checkable: true
            checked: App.settings.line_numbers === true
            onTriggered: App.setSetting("line_numbers", checked ? "true" : "false")
        }
        UqMenuItem {
            text: qsTr("Show spaces and line ends")
            checkable: true
            checked: App.settings.show_whitespace === true
            onTriggered: App.setSetting("show_whitespace", checked ? "true" : "false")
        }
        UqMenuItem {
            text: qsTr("Markdown preview")
            checkable: true
            checked: App.settings.markdown_preview === true
            onTriggered: App.setSetting("markdown_preview", checked ? "true" : "false")
        }
    }
    MenuSeparator {}
    UqMenuItem { text: qsTr("Settings…"); onTriggered: menu.win.openSettings() }
    UqMenuItem { text: qsTr("Keyboard shortcuts (F1)"); onTriggered: menu.win.showKeys() }
    UqMenuItem {
        text: qsTr("Make uQword the default editor")
        visible: !App.isDefault
        height: visible ? implicitHeight : 0
        onTriggered: App.makeDefault()
    }
    MenuSeparator {}
    UqMenuItem { text: qsTr("Close tab"); enabled: menu.ed !== null; onTriggered: menu.actions.close(menu.win.current) }
    UqMenuItem { text: qsTr("Reopen closed tab"); enabled: menu.actions.closed.length > 0; onTriggered: menu.actions.reopenClosed() }
    UqMenuItem { text: qsTr("Quit"); onTriggered: menu.win.close() }
}
