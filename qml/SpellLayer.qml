import QtQuick
import QtQuick.Controls
import Uqword

// Spell check for one editor: red lines under unknown words in the part in view, and a menu of
// other spellings on a right click on such a word (or Ctrl+. with the cursor in it). Prose only:
// plain text, Markdown and rich text documents; code is left alone.
Item {
    id: spelling

    required property Item area      // the TextArea
    required property Item flick     // its Flickable
    required property EditorHelper tool    // the EditorHelper (replaceRange)
    property bool prose: true
    property bool markdown: false
    readonly property bool on: App.settings.spell_check === true && prose
    readonly property bool available: marks.available
    signal said(string text)
    function tell(text) { console.info("spell: " + text); said(text); }

    anchors.fill: parent

    /// The menu for the word at `position`; false when that word is spelt right (or isn't one).
    function offer(position, x, y, always) {
        if (!on || !marks.available)
            return false;
        const w = marks.wordAt(position);
        if (w.word === "" || (!w.wrong && !always))
            return false;
        if (!w.wrong) {
            spelling.tell(qsTr("“%1” is spelt right").arg(w.word));
            return true;
        }
        menu.word = w;
        menu.choices = marks.suggest(w.word);
        menu.popup(area, x, y);
        return true;
    }
    function offerAtCursor() {
        if (!on)
            return spelling.tell(prose ? qsTr("Spell check is off (Settings)") : qsTr("Spell check is for text, not code"));
        if (!marks.available)
            return spelling.tell(qsTr("No dictionary is installed for your language (hunspell)"));
        const r = area.cursorRectangle;
        offer(area.cursorPosition, r.x, r.y + r.height, true);
    }
    /// F7: the cursor goes to the next unknown word.
    function next() {
        if (!on || !marks.available)
            return offerAtCursor();
        const at = marks.nextWrong(area.cursorPosition);
        if (at < 0)
            return spelling.tell(qsTr("No spelling mistakes found"));
        area.cursorPosition = at;
        const r = area.cursorRectangle;
        offer(at, r.x, r.y + r.height, false);
    }

    SpellMarks {
        id: marks
        y: spelling.flick.contentY
        width: parent.width
        height: spelling.flick.height
        visible: spelling.on
        document: spelling.area.textDocument
        originX: spelling.area.leftPadding
        originY: spelling.area.topPadding
        viewTop: spelling.flick.contentY
        viewHeight: spelling.flick.height
        language: App.settings.spell_language || ""
        markdown: spelling.markdown
        color: Theme.error
    }

    Menu {
        id: menu
        property var word: ({})
        property var choices: []
        Repeater {
            model: menu.choices
            delegate: UqMenuItem {
                required property string modelData
                text: modelData
                font.bold: true
                onTriggered: spelling.tool.replaceRange(menu.word.start, menu.word.end, modelData)
            }
        }
        UqMenuItem { text: qsTr("No other spelling found"); enabled: false; visible: menu.choices.length === 0; height: visible ? implicitHeight : 0 }
        MenuSeparator {}
        UqMenuItem {
            text: qsTr("Add “%1” to the dictionary").arg(menu.word.word || "")
            onTriggered: marks.learn(menu.word.word)
        }
    }
}
