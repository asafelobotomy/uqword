import QtQuick
import QtQuick.Controls
import Uqword

// The ☰ menu: files, export, view switches, and the way to settings.
Menu {
    id: menu
    property var win
    property var actions
    readonly property var ed: win.editor

    MenuItem { text: qsTr("New"); onTriggered: menu.actions.newDocument() }
    MenuItem { text: qsTr("New note"); onTriggered: menu.actions.newNote("") }
    MenuItem { text: qsTr("Open…"); onTriggered: menu.actions.openDialog() }
    Menu {
        id: recentMenu
        title: qsTr("Open recent")
        enabled: App.recent.length > 0
        Repeater {
            model: App.recent
            delegate: MenuItem {
                required property string modelData
                text: modelData.replace(App.homeFolder(), "~")
                onTriggered: menu.actions.openFiles([modelData], 0)
            }
        }
        MenuSeparator {}
        MenuItem { text: qsTr("Clear the list"); onTriggered: App.clearRecent() }
    }
    MenuSeparator {}
    MenuItem { text: qsTr("Save"); enabled: menu.ed !== null; onTriggered: menu.actions.save(menu.win.current) }
    MenuItem { text: qsTr("Save as…"); enabled: menu.ed !== null; onTriggered: menu.actions.saveAs(menu.win.current) }
    MenuItem { text: qsTr("Save all"); onTriggered: menu.actions.saveAll() }
    MenuItem { text: qsTr("Export as PDF…"); enabled: menu.ed !== null; onTriggered: menu.actions.exportDoc("pdf") }
    MenuItem {
        text: qsTr("Export as web page…")
        enabled: menu.ed !== null && menu.ed.isMarkdown
        onTriggered: menu.actions.exportDoc("html")
    }
    MenuSeparator {}
    MenuItem { text: qsTr("Find and replace…"); enabled: menu.ed !== null; onTriggered: menu.win.find(true) }
    MenuItem { text: qsTr("Go to line…"); enabled: menu.ed !== null; onTriggered: menu.win.goToLine() }
    MenuItem { text: qsTr("Language…"); enabled: menu.ed !== null; onTriggered: menu.win.pickLanguage() }
    MenuSeparator {}
    MenuItem {
        text: qsTr("Wrap long lines")
        checkable: true
        checked: menu.ed !== null && menu.ed.wrapping
        onTriggered: App.setSetting("word_wrap", checked ? "on" : "off")
    }
    MenuItem {
        text: qsTr("Line numbers")
        checkable: true
        checked: App.settings.line_numbers === true
        onTriggered: App.setSetting("line_numbers", checked ? "true" : "false")
    }
    MenuItem {
        text: qsTr("Markdown preview")
        checkable: true
        checked: App.settings.markdown_preview === true
        onTriggered: App.setSetting("markdown_preview", checked ? "true" : "false")
    }
    MenuSeparator {}
    MenuItem { text: qsTr("Settings…"); onTriggered: menu.win.openSettings() }
    MenuItem {
        text: qsTr("Make uQword the default editor")
        visible: !App.isDefault
        height: visible ? implicitHeight : 0
        onTriggered: App.makeDefault()
    }
    MenuItem { text: qsTr("Close tab"); enabled: menu.ed !== null; onTriggered: menu.actions.close(menu.win.current) }
    MenuItem { text: qsTr("Quit"); onTriggered: menu.win.close() }
}
