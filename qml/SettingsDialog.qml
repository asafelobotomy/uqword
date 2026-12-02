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

    contentItem: ScrollView {
        clip: true
        contentWidth: availableWidth
        ColumnLayout {
            width: parent.width
            spacing: 4
            Heading { text: qsTr("Text") }
            Row2 {
                label: qsTr("Font")
                TextField {
                    Layout.preferredWidth: 200
                    placeholderText: Theme.fontMono
                    text: App.settings.font_family || ""
                    onEditingFinished: if (text !== (App.settings.font_family || "")) dlg.set("font_family", text)
                }
            }
            Row2 {
                label: qsTr("Size")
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
            Heading { text: qsTr("Saving") }
            Switch2 { label: qsTr("Remove spaces at line ends"); key: "trim_trailing" }
            Switch2 { label: qsTr("End with a line break"); key: "final_newline" }
            Choice { label: qsTr("Save by itself"); key: "autosave"; values: ["off", "leave", "pause"]; names: [qsTr("Never"), qsTr("When you switch away"), qsTr("After a pause in typing")] }
            Choice { label: qsTr("When uQword starts"); key: "startup"; values: ["previous", "blank"]; names: [qsTr("Reopen what was open"), qsTr("Start with a blank page")] }
            Hint { text: qsTr("Unsaved work is kept as you type, so it comes back after a crash or a logout either way.") }
            Heading { text: qsTr("Markdown and notes") }
            Switch2 { label: qsTr("Show Markdown formatted beside the text"); key: "markdown_preview" }
            Row2 {
                label: qsTr("Notes folder")
                TextField {
                    Layout.preferredWidth: 220
                    text: App.settings.notes || ""
                    onEditingFinished: if (text !== App.settings.notes) dlg.set("notes", text)
                }
            }
            Label {
                id: note
                Layout.fillWidth: true
                Layout.margins: 18
                visible: text !== ""
                color: Theme.error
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
        property string label
        Layout.fillWidth: true
        Layout.leftMargin: 18
        Layout.rightMargin: 18
        Layout.minimumHeight: 38
        spacing: 12
        Label { Layout.fillWidth: true; text: parent.label; color: Theme.text; wrapMode: Text.Wrap }
    }
    component Switch2: Row2 {
        id: sw
        property string key
        ThemedSwitch {
            checked: App.settings[sw.key] === true
            onToggled: dlg.set(sw.key, checked ? "true" : "false")
        }
    }
    component Choice: Row2 {
        id: ch
        property string key
        property var values: []
        property var names: []
        ComboBox {
            Layout.preferredWidth: 210
            model: ch.names
            currentIndex: Math.max(0, ch.values.indexOf(String(App.settings[ch.key])))
            onActivated: i => dlg.set(ch.key, ch.values[i])
        }
    }
}
