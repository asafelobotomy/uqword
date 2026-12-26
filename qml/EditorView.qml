import QtQuick
import QtQuick.Controls
import Uqword
import "logic.js" as Logic

// One document: the line numbers, the text (highlighted by EditorHelper) and, for Markdown, the
// formatted preview beside it. Edits worked out in logic.js/markdown.js go through `apply`, so
// each is one undo step.
Item {
    id: view

    required property int index
    required property string uid
    required property string language
    required property bool readOnly
    /// A rich text document (.odt): formatted text, edited with RichBar, no code tools.
    required property bool rich
    property bool previewWanted: true

    readonly property alias area: area
    readonly property alias helper: helper
    readonly property alias modal: modal
    readonly property alias richHelper: richHelper
    readonly property alias spell: spell
    readonly property alias cursors: cursors
    readonly property alias more: more
    readonly property bool isRich: rich
    readonly property bool isMarkdown: language === "Markdown" && !rich
    readonly property bool wrapping: rich || App.settings.word_wrap === "on"
                                     || (App.settings.word_wrap === "auto" && (language === "" || isMarkdown))
    readonly property bool previewShown: isMarkdown && App.settings.markdown_preview && previewWanted
                                         && width > 640
    readonly property string indentUnit: Logic.indentUnit(App.settings.indent === "tabs",
                                                          Number(App.settings.tab_width))
    readonly property int line: helper.lineOf(area.cursorPosition)
    readonly property int column: helper.columnOf(area.cursorPosition)

    signal edited()
    /// A window action asked for by Vim or nano keys: save, close, find, goToLine...
    signal command(string name)
    signal said(string text)
    signal noteLink(string title)

    function apply(e) {
        if (!e)
            return false;
        helper.replaceRange(e.start, e.end, e.text);
        if (e.selStart === e.selEnd)
            area.cursorPosition = e.selEnd;
        else
            area.select(e.selStart, e.selEnd);
        return true;
    }
    /// The words, without a rich document's markup.
    function plainText() { return rich ? richHelper.plainText() : area.text; }
    function load(text) {
        area.text = text;
        area.textDocument.modified = false;
        // Rich text settles its layout a moment later, which marks it changed: it isn't.
        if (rich)
            Qt.callLater(() => area.textDocument.modified = false);
        area.cursorPosition = 0;
    }
    function goToLine(n, col) {
        area.cursorPosition = helper.positionOfLine(Math.max(0, n - 1)) + (col || 0);
        area.forceActiveFocus();
    }
    function focusText() { area.forceActiveFocus(); }
    /// The note a [[link]] at `position` names ("" when there is none there; Markdown only).
    function linkAt(position) {
        if (!isMarkdown)
            return "";
        const text = area.text, from = text.lastIndexOf("\n", position - 1) + 1;
        const to = text.indexOf("\n", position);
        return NoteLinks.at(text.slice(from, to < 0 ? text.length : to), position - from);
    }
    /// Alt+Return: to the note the link under the cursor names.
    function followLink() {
        const title = linkAt(area.cursorPosition);
        if (title === "")
            return view.said(qsTr("The cursor isn't in a [[link to a note]]"));
        view.noteLink(title);
    }

    EditorHelper {
        id: helper
        document: area.textDocument
        language: view.rich ? "" : view.language
        syntax: !view.rich
    }

    RichHelper {
        id: richHelper
        document: view.rich ? area.textDocument : null
    }

    LineNumbers {
        id: gutter
        visible: App.settings.line_numbers === true && !view.rich
        width: visible ? neededWidth : 0
        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
        document: area.textDocument
        offsetY: area.topPadding - flick.contentY
        currentLine: view.line
        font: area.font
        color: Qt.alpha(Theme.textMuted, 0.7)
        currentColor: Theme.text
    }

    Flickable {
        id: flick
        anchors { left: gutter.right; top: parent.top; bottom: parent.bottom }
        width: (view.width - gutter.width) * (view.previewShown ? 0.5 : 1)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: UqScrollBar {}
        ScrollBar.horizontal: UqScrollBar {}

        TextArea.flickable: TextArea {
            id: area
            textFormat: view.rich ? TextEdit.RichText : TextEdit.PlainText
            wrapMode: view.wrapping ? TextEdit.Wrap : TextEdit.NoWrap
            readOnly: view.readOnly
            selectByMouse: true
            persistentSelection: true
            color: view.rich ? "#1f1f1f" : Theme.text
            selectionColor: view.rich ? Qt.alpha(Theme.accent, 0.35) : Theme.selection
            selectedTextColor: view.rich ? "#1f1f1f" : Theme.text
            placeholderText: view.isMarkdown ? qsTr("Write in Markdown…") : view.rich ? qsTr("Write your document…") : qsTr("Start typing…")
            placeholderTextColor: view.rich ? "#8a8a8a" : Theme.textMuted
            font.family: view.rich ? Theme.fontUi : Theme.editorFont
            font.pointSize: (view.rich ? 11 : Theme.editorSize) * (Window.window ? Window.window.zoom : 1)
            tabStopDistance: fontMetrics.averageCharacterWidth * Number(App.settings.tab_width)
            // A rich document sits in a page-wide column in the middle, like a word processor.
            readonly property real side: view.rich ? Math.max(32, (flick.width - 780) / 2) : 0
            leftPadding: view.rich ? side : 8
            rightPadding: view.rich ? side : 12
            topPadding: view.rich ? 44 : 8
            bottomPadding: 8
            Accessible.name: qsTr("Document text")
            // Behind the text (z below the TextArea's own drawing), scrolling with it.
            Item {
                z: -1
                anchors.fill: parent
                // A rich document is written on a page, as it prints: dark text on paper.
                Rectangle {
                    visible: view.rich
                    x: Math.max(6, area.side - 36)
                    y: 12
                    width: flick.width - 2 * x
                    height: Math.max(flick.height - 24, area.contentHeight + 48)
                    color: "#fbfbf9"
                    radius: 3
                    border.color: Qt.alpha("#000000", 0.25)
                }
                Rectangle {
                    visible: App.settings.highlight_line === true && !view.rich && area.selectionStart === area.selectionEnd
                             && area.activeFocus
                    y: area.cursorRectangle.y
                    width: Math.max(area.width, flick.width)
                    height: area.cursorRectangle.height
                    color: Theme.currentLine
                }
                Rectangle {
                    id: bracket
                    property int at: area.activeFocus ? helper.matchingBracket(area.cursorPosition) : -1
                    property rect r: at >= 0 ? area.positionToRectangle(at) : Qt.rect(0, 0, 0, 0)
                    visible: at >= 0
                    x: r.x - 1
                    y: r.y
                    width: fontMetrics.averageCharacterWidth + 2
                    height: r.height
                    radius: 3
                    color: "transparent"
                    border.color: Qt.alpha(Theme.accent, 0.8)
                    border.width: 1
                }
            }
            SpellLayer {
                id: spell
                area: area
                flick: flick
                tool: helper
                prose: view.rich || view.language === "" || view.isMarkdown
                markdown: view.isMarkdown
                onSaid: text => view.said(text)
            }
            MoreCursors {
                id: more
                y: flick.contentY
                width: parent.width
                height: flick.height
                document: area.textDocument
                originX: area.leftPadding
                originY: area.topPadding
                viewTop: flick.contentY
                viewHeight: flick.height
                color: Theme.accent
                selectionColor: Qt.alpha(Theme.accent, 0.35)
            }
            onCursorPositionChanged: cursors.moved()
            // uq-nav: Ctrl+Alt+Down/Up and Ctrl+Shift+D add cursors, Esc goes back to one, Alt+Return follows a link
            TapHandler {
                id: click
                onTapped: p => {
                    const at = area.positionAt(p.position.x, p.position.y);
                    // Ctrl+click on a [[link]] goes to that note.
                    if ((click.point.modifiers & Qt.ControlModifier) && view.linkAt(at) !== "")
                        return view.noteLink(view.linkAt(at));
                    cursors.clicked(at, (click.point.modifiers & Qt.AltModifier) !== 0);
                }
            }
            // A right click on a word marked as misspelt offers other spellings.
            // uq-nav: Ctrl+. offers the spellings of the word at the cursor, F7 of the next misspelt one
            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: point => spell.offer(area.positionAt(point.position.x, point.position.y), point.position.x, point.position.y, false)
            }
            WhitespaceMarks {
                // Only the part in view, so a long file doesn't make a huge painted image.
                y: flick.contentY
                width: parent.width
                height: flick.height
                visible: App.settings.show_whitespace === true && !view.rich
                document: area.textDocument
                originX: area.leftPadding
                originY: area.topPadding
                viewTop: flick.contentY
                viewHeight: flick.height
                font: area.font
                color: Qt.alpha(Theme.textMuted, 0.6)
            }
            background: null
            onTextChanged: view.edited()
            Keys.onPressed: event => {
                if (view.rich)
                    return;     // rich text: the text area's own keys
                if (modal.handle(event) || cursors.handle(event))
                    event.accepted = true;
                else
                    keys.handle(event);
            }
            // Vim's normal and visual modes show a block on the character.
            cursorDelegate: Rectangle {
                width: modal.block ? fontMetrics.averageCharacterWidth : 2
                color: modal.block ? Qt.alpha(Theme.accent, 0.45) : Theme.accent
            }
        }
    }

    FontMetrics {
        id: fontMetrics
        font: area.font
    }

    EditorKeys {
        id: keys
        view: view
    }
    MoreKeys {
        id: cursors
        view: view
        more: more
        onSaid: text => view.said(text)
    }
    ModalKeys {
        id: modal
        view: view
        onCommand: n => view.command(n)
    }

    Rectangle {
        visible: view.previewShown
        anchors { left: flick.right; top: parent.top; bottom: parent.bottom }
        width: 1
        color: Theme.border
    }

    Loader {
        active: view.previewShown
        anchors { left: flick.right; leftMargin: 1; right: parent.right; top: parent.top; bottom: parent.bottom }
        sourceComponent: MarkdownPreview {
            source: area.text
            onNoteLink: title => view.noteLink(title)
        }
    }
}
