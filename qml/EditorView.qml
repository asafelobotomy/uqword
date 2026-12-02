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
    property bool previewWanted: true

    readonly property alias area: area
    readonly property alias helper: helper
    readonly property alias modal: modal
    readonly property bool isMarkdown: language === "Markdown"
    readonly property bool wrapping: App.settings.word_wrap === "on"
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
    function load(text) {
        area.text = text;
        area.textDocument.modified = false;
        area.cursorPosition = 0;
    }
    function goToLine(n, col) {
        area.cursorPosition = helper.positionOfLine(Math.max(0, n - 1)) + (col || 0);
        area.forceActiveFocus();
    }
    function focusText() { area.forceActiveFocus(); }

    EditorHelper {
        id: helper
        document: area.textDocument
        language: view.language
    }

    LineNumbers {
        id: gutter
        visible: App.settings.line_numbers === true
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
        ScrollBar.vertical: ScrollBar { minimumSize: 0.04 }
        ScrollBar.horizontal: ScrollBar { minimumSize: 0.04 }

        TextArea.flickable: TextArea {
            id: area
            textFormat: TextEdit.PlainText
            wrapMode: view.wrapping ? TextEdit.Wrap : TextEdit.NoWrap
            readOnly: view.readOnly
            selectByMouse: true
            persistentSelection: true
            color: Theme.text
            selectionColor: Theme.selection
            selectedTextColor: Theme.text
            placeholderText: view.isMarkdown ? qsTr("Write in Markdown…") : qsTr("Start typing…")
            placeholderTextColor: Theme.textMuted
            font.family: Theme.editorFont
            font.pointSize: Theme.editorSize * (Window.window ? Window.window.zoom : 1)
            tabStopDistance: fontMetrics.averageCharacterWidth * Number(App.settings.tab_width)
            leftPadding: 8
            rightPadding: 12
            topPadding: 8
            bottomPadding: 8
            Accessible.name: qsTr("Document text")
            // Behind the text (z below the TextArea's own drawing), scrolling with it.
            Item {
                z: -1
                anchors.fill: parent
                Rectangle {
                    visible: App.settings.highlight_line === true && area.selectionStart === area.selectionEnd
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
            WhitespaceMarks {
                // Only the part in view, so a long file doesn't make a huge painted image.
                y: flick.contentY
                width: parent.width
                height: flick.height
                visible: App.settings.show_whitespace === true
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
                if (modal.handle(event))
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

    MarkdownPreview {
        visible: view.previewShown
        anchors { left: flick.right; leftMargin: 1; right: parent.right; top: parent.top; bottom: parent.bottom }
        source: view.previewShown ? area.text : ""
    }
}
