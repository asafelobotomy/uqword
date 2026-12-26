import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// uQword's settings in the app (Ctrl+,): the same ones as uQ Settings' Text editor page, saved
// to ~/.config/uqword/config.json.
Dialog {
    id: dlg
    anchors.centerIn: Overlay.overlay
    modal: true
    width: Math.min(560, Overlay.overlay ? Overlay.overlay.width - 40 : 560)
    height: Math.min(640, Overlay.overlay ? Overlay.overlay.height - 40 : 640)
    padding: 0
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    header: RowLayout {
        Label {
            Layout.fillWidth: true
            Layout.margins: 18
            text: qsTr("Settings")
            font.pointSize: Theme.bodySize + 3
            font.weight: Font.DemiBold
            color: Theme.text
        }
        IconButton { Layout.rightMargin: 10; iconName: "close"; tip: qsTr("Close"); size: 32; onClicked: dlg.close() }
    }

    function set(key, value) {
        const e = App.setSetting(key, value);
        note.text = e;
    }

    contentItem: UqScrollView {
        clip: true
        contentWidth: availableWidth
        ColumnLayout {
            width: parent.width
            spacing: 4
            Heading { text: qsTr("Text") }
            Row2 {
                label: qsTr("Font")
                key: "font_family"
                function words(value) { return value || Theme.fontMono; }
                TextField {
                    Layout.preferredWidth: 200
                    Accessible.name: qsTr("Font")
                    placeholderText: Theme.fontMono
                    text: App.settings.font_family || ""
                    onEditingFinished: if (text !== (App.settings.font_family || "")) dlg.set("font_family", text)
                }
            }
            Row2 {
                label: qsTr("Size")
                key: "font_size"
                function words(value) { return value || qsTr("uQ's"); }
                SpinBox {
                    from: 0; to: 48
                    value: App.settings.font_size ? Number(App.settings.font_size) : 0
                    textFromValue: v => v === 0 ? qsTr("uQ's") : String(v)
                    valueFromText: t => parseInt(t, 10) || 0
                    onValueModified: dlg.set("font_size", value < 6 ? "" : String(value))
                }
            }
            Choice { label: qsTr("Wrap long lines"); key: "word_wrap"; values: ["auto", "on", "off"]; names: [qsTr("Prose only"), qsTr("Always"), qsTr("Never")] }
            Switch2 { label: qsTr("Line numbers"); key: "line_numbers" }
            Switch2 { label: qsTr("Shade the current line"); key: "highlight_line" }
            Switch2 { label: qsTr("Show spaces and line ends"); key: "show_whitespace" }
            Heading { text: qsTr("Typing") }
            Choice { label: qsTr("Editing keys"); key: "keys"; values: ["standard", "vim", "nano"]; names: [qsTr("Standard"), qsTr("Vim"), qsTr("nano")] }
            Hint { text: qsTr("Vim: Esc for commands, i to type, :w to save. nano: Ctrl+K cuts a line, Ctrl+U pastes, Ctrl+O saves, Ctrl+G shows the keys.") }
            Choice { label: qsTr("Tab key inserts"); key: "indent"; values: ["spaces", "tabs"]; names: [qsTr("Spaces"), qsTr("A tab")] }
            Choice { label: qsTr("Tab width"); key: "tab_width"; values: ["2", "4", "8"]; names: ["2", "4", "8"] }
            Switch2 { label: qsTr("Keep the indent on a new line"); key: "auto_indent" }
            Switch2 { label: qsTr("Close brackets and quotes"); key: "auto_pairs" }
            Switch2 { label: qsTr("Check spelling"); key: "spell_check" }
            Hint { text: qsTr("In text, Markdown and documents, not in code. F7 goes to the next misspelt word; right-click one for other spellings. It uses your system's language; for another, run: uqword config set spell_language de_DE") }
            Heading { text: qsTr("Saving") }
            Switch2 { label: qsTr("Remove spaces at line ends"); key: "trim_trailing" }
            Switch2 { label: qsTr("End with a line break"); key: "final_newline" }
            Choice { label: qsTr("Save by itself"); key: "autosave"; values: ["off", "leave", "pause"]; names: [qsTr("Never"), qsTr("When you switch away"), qsTr("After a pause in typing")] }
            Choice { label: qsTr("When uQword starts"); key: "startup"; values: ["previous", "blank"]; names: [qsTr("What was open"), qsTr("A blank page")] }
            Hint { text: qsTr("Unsaved work is kept as you type, so it comes back after a crash or a logout either way.") }
            Heading { text: qsTr("Markdown and notes") }
            Switch2 { label: qsTr("Show Markdown formatted beside the text"); key: "markdown_preview" }
            Row2 {
                label: qsTr("Notes folder")
                key: "notes"
                TextField {
                    Layout.preferredWidth: 220
                    Accessible.name: qsTr("Notes folder")
                    text: App.settings.notes || ""
                    onEditingFinished: if (text !== App.settings.notes) dlg.set("notes", text)
                }
            }
            UqErrorLine {
                id: note
                Layout.fillWidth: true
                Layout.margins: 18
                visible: text !== ""
                wrapMode: Text.Wrap
            }
            Row2 {
                label: App.isDefault ? qsTr("uQword opens your text and code files") : qsTr("Open text and code files with uQword")
                PillButton { visible: !App.isDefault; text: qsTr("Make default"); onClicked: App.makeDefault() }
            }
            Item { Layout.preferredHeight: 12 }
        }
    }

    component Heading: Label {
        Layout.topMargin: 14
        Layout.leftMargin: 18
        color: Theme.accent
        font.weight: Font.DemiBold
    }
    component Hint: Label {
        Layout.fillWidth: true
        Layout.leftMargin: 18
        Layout.rightMargin: 18
        color: Theme.textMuted
        wrapMode: Text.Wrap
        font.pointSize: Theme.bodySize - 1
    }
    component Row2: RowLayout {
        id: row
        property string label
        /// The setting the row holds; "" for a row that isn't one.
        property string key: ""
        /// A default in words, as the row's control shows it.
        function words(value) {
            return value === true ? qsTr("On") : value === false ? qsTr("Off") : String(value ?? "");
        }
        Layout.fillWidth: true
        Layout.leftMargin: 18
        Layout.rightMargin: 18
        Layout.minimumHeight: 38
        spacing: 12
        Label { Layout.fillWidth: true; textFormat: Text.PlainText; text: row.label; color: Theme.text; wrapMode: Text.Wrap }
        UqChangedMark {
            on: Theme.tokens.highlightChanged !== false
            changed: row.key !== "" && String(App.settings[row.key]) !== String(App.defaults[row.key])
            defaultText: row.words(App.defaults[row.key])
            settingName: row.label
            accent: Theme.accent
            radius: Theme.radius
            onPutBack: dlg.set(row.key, String(App.defaults[row.key]))
        }
    }
    component Switch2: Row2 {
        id: sw
        ThemedSwitch {
            checked: App.settings[sw.key] === true
            onToggled: dlg.set(sw.key, checked ? "true" : "false")
        }
    }
    component Choice: Row2 {
        id: ch
        property var values: []
        property var names: []
        function words(value) {
            return ch.names[ch.values.indexOf(String(value))] ?? String(value);
        }
        UqCombo {
            Layout.preferredWidth: 210
            model: ch.names
            currentIndex: Math.max(0, ch.values.indexOf(String(App.settings[ch.key])))
            onActivated: i => dlg.set(ch.key, ch.values[i])
        }
    }
}
