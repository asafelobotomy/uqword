import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword
import "logic.js" as Logic

ApplicationWindow {
    id: win
    width: 1180
    height: 760
    minimumWidth: 520
    minimumHeight: 320
    visible: true
    title: Logic.windowTitle(current >= 0 ? docs.get(current) : null)
    color: Theme.bg

    property int current: -1
    property real zoom: 1
    property bool notesOpen: false
    property bool folderFindOpen: false
    readonly property Item editor: current >= 0 ? editors.itemAt(current) : null
    readonly property var doc: current >= 0 && current < docs.count ? docs.get(current) : null

    palette.window: Theme.surface
    palette.windowText: Theme.text
    palette.base: Theme.bg
    palette.alternateBase: Theme.surface
    palette.text: Theme.text
    palette.button: Theme.surfaceAlt
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentText
    palette.light: Theme.overlay
    palette.mid: Theme.border
    palette.dark: Theme.border
    palette.link: Theme.accent
    palette.toolTipBase: Theme.overlay
    palette.toolTipText: Theme.text
    palette.placeholderText: Theme.textMuted
    font.family: Theme.fontUi
    font.pointSize: Theme.bodySize

    ListModel { id: docs }

    DocActions {
        id: actions
        win: win
        docs: docs
        editors: editors
        disk: disk
        session: session
    }
    SessionKeeper {
        id: session
        win: win
        docs: docs
        actions: actions
    }
    DiskWatch {
        id: disk
        win: win
        docs: docs
        actions: actions
    }

    Component.onCompleted: session.start()
    onClosing: close => session.quit(close)
    onCurrentChanged: if (editor) Qt.callLater(() => editor && editor.focusText())

    Connections {
        target: App
        function onOpenRequested(files, line) {
            actions.openFiles(files, line);
            App.raise();
        }
    }

    Shortcuts { win: win; actions: actions }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TopBar {
            id: topBar
            Layout.fillWidth: true
            Keys.onEscapePressed: win.toText()
            win: win
            docs: docs
            actions: actions
        }

        AdminBar {
            Layout.fillWidth: true
            visible: win.doc !== null && win.doc.path !== "" && !win.doc.rich && (win.doc.readOnly || win.doc.admin)
                     && App.exists(win.doc.path)
            name: win.doc ? win.doc.name : ""
            admin: win.doc !== null && win.doc.admin
            onEditAsAdmin: actions.editAsAdmin(win.current)
        }
        DiskBar {
            Layout.fillWidth: true
            visible: win.doc !== null && win.doc.conflict !== ""
            kind: win.doc ? win.doc.conflict : ""
            name: win.doc ? win.doc.name : ""
            lost: win.doc ? win.doc.lost : ""
            onReload: kind === "reduced" ? actions.saveAs(win.current) : disk.reload(win.current, false)
            onKeep: kind === "reduced" ? disk.accept(win.current) : disk.keep(win.current)
        }

        FormatBar {
            Keys.onEscapePressed: win.toText()
            Layout.fillWidth: true
            visible: win.editor !== null && win.editor.isMarkdown && !win.editor.readOnly
            editor: win.editor
        }
        RichBar {
            Keys.onEscapePressed: win.toText()
            Layout.fillWidth: true
            visible: win.editor !== null && win.editor.isRich && !win.editor.readOnly
            editor: visible ? win.editor : null
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            NotesPanel {
                id: notes
                visible: win.notesOpen
                Layout.preferredWidth: 280
                Layout.fillHeight: true
                onOpenNote: path => actions.openFiles([path], 0)
                onNewNote: title => actions.newNote(title)
            }
            FolderPanel {
                id: folderFind
                visible: win.folderFindOpen
                Layout.preferredWidth: 320
                Layout.fillHeight: true
                docPath: win.doc ? win.doc.path : ""
                Keys.onEscapePressed: win.findInFolder()
                onOpenAt: (path, line, column) => actions.openAt(path, line, column)
            }
            Rectangle {
                visible: win.notesOpen || win.folderFindOpen
                Layout.fillHeight: true
                implicitWidth: 1
                color: Theme.border
            }

            StackLayout {
                id: stack
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: docs.count > 0
                currentIndex: win.current

                Repeater {
                    id: editors
                    model: docs
                    delegate: EditorView {
                        id: ed
                        onEdited: session.touched()
                        onCommand: n => win.modalCommand(ed.index, n)
                        onSaid: text => win.say(text)
                        onNoteLink: title => actions.openNoteLink(title)
                        Component.onCompleted: actions.attach(ed)
                        Connections {
                            target: ed.area.textDocument
                            function onModifiedChanged() {
                                if (ed.index < docs.count)
                                    docs.setProperty(ed.index, "modified", ed.area.textDocument.modified);
                            }
                        }
                    }
                }
            }

            StartView {
                visible: docs.count === 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                onNewDocument: actions.newDocument()
                onOpenFile: actions.openDialog()
                onOpenRecent: path => actions.openFiles([path], 0)
                onShowNotes: win.notesOpen = true
            }
        }

        FindBar {
            id: findBar
            Layout.fillWidth: true
            editor: win.editor
        }

        NanoBar {
            Layout.fillWidth: true
            visible: win.editor !== null && App.settings.keys === "nano" && win.editor.modal.nanoHelp
        }
        StatusBar {
            Keys.onEscapePressed: win.toText()
            Layout.fillWidth: true
            visible: win.editor !== null
            win: win
            actions: actions
        }
    }

    function toText() { if (editor) editor.focusText(); }
    /// F6: from the text to the first button of the top bar, and back.
    function switchArea() {
        if (editor && !editor.area.activeFocus)
            editor.focusText();
        else
            topBar.nextItemInFocusChain().forceActiveFocus(Qt.TabFocusReason);
    }
    // A focused button that hides or can't be pressed any more (Save, once saved) leaves the keys
    // with nothing on screen: the text takes them.
    readonly property bool keysLost: active && (!activeFocusItem || activeFocusItem === contentItem
                                                || !activeFocusItem.parent || !activeFocusItem.visible)
    onKeysLostChanged: Qt.callLater(keepKeys)
    function keepKeys() { if (keysLost) toText(); }

    function find(replace) { if (editor) findBar.open(replace, editor.area.selectedText); }
    function findAgain(backward) { findBar.step(backward); }
    function goToLine() { if (editor) goTo.get().open(); }
    function pickLanguage() { if (editor) languages.get().open(); }
    function toggleNotes() {
        notesOpen = !notesOpen;
        if (notesOpen) {
            folderFindOpen = false;
            notes.refresh();
        }
    }
    /// Ctrl+Shift+F: the Find in folder panel, with the selected words; again to close it.
    function findInFolder() {
        folderFindOpen = !folderFindOpen;
        if (!folderFindOpen)
            return toText();
        notesOpen = false;
        folderFind.open(editor ? editor.area.selectedText : "");
    }

    Lazy {
        id: goTo
        GoToLine { editor: win.editor }
    }
    Lazy {
        id: languages
        LanguagePicker { onPicked: name => actions.setLanguage(name) }
    }
    Lazy {
        id: settingsDialog
        SettingsDialog {}
    }
    function openSettings() { settingsDialog.get().open(); }
    Lazy {
        id: keysHelp
        KeysHelp {}
    }
    function showKeys() { keysHelp.get().open(); }

    Toast { id: toast }

    // Files dropped on the window open as tabs.
    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: drop => {
            const files = drop.urls.filter(u => String(u).startsWith("file:"));
            if (files.length === 0)
                return;
            actions.openFiles(files, 0);
            drop.acceptProposedAction();
        }
    }
    function say(text) { toast.show(text); }
    /// What Vim's : commands and nano's keys ask the window for.
    function modalCommand(i, name) {
        switch (name) {
        case "save": return actions.save(i);
        case "close": return actions.close(i);
        case "closeForce": return actions.remove(i);
        case "saveClose": return actions.save(i, ok => { if (ok) actions.close(i); });
        case "saveAll": return actions.saveAll();
        case "saveQuit": actions.saveAll(); return win.close();
        case "quit": return win.close();
        case "find": return find(false);
        case "replace": return find(true);
        case "goToLine": return goToLine();
        case "open": return actions.openDialog();
        case "where": return editor && say(qsTr("Line %1 of %2, column %3").arg(editor.line + 1)
                                           .arg(editor.helper.lineCount).arg(editor.column + 1));
        }
    }
}
