// uQword's page in uQ Settings (docs/settings-pages.md in the uQ repository), laid out like
// Settings' own pages (uq_api = 2). Every read and change is a `uqword` command declared in
// page.toml; all text goes through UqLabel. The pure parts live in logic.js.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.uq.settings
import "logic.js" as Logic

SettingsPage {
    id: page

    property var ctx
    property string highlight
    /// What the last reads said: null until the first answer.
    property var config: null
    /// The same with their defaults, as `config show` lists them.
    property var settings: []
    /// The rows that aren't at their default: Settings marks them and puts one back.
    readonly property var changedSettings: Logic.changed(page.settings)
    property var defaults: null
    property string configError: ""
    property string notesSummary: ""
    /// The key whose change is running ("" when none), and what each change said, by key.
    property string workingKey: ""
    property var notes: ({})
    property bool dead: false
    property var watches: []
    readonly property bool ready: config !== null && workingKey === ""
    readonly property color errorColor: (ctx && ctx.theme.colors && ctx.theme.colors.error) || "red"
    readonly property color mutedColor: (ctx && ctx.theme.colors && ctx.theme.colors.text_muted) || "gray"

    pageId: "uqword"

    Component.onDestruction: dead = true

    onCtxChanged: {
        if (!ctx)
            return;
        page.watches.push(ctx.command.watch("config", r => {
            if (page.dead)
                return;
            const c = Logic.parseConfig(r);
            page.configError = c.ok ? "" : c.error;
            if (c.ok) {
                page.config = c.values;
                page.settings = c.settings;
            }
        }));
        page.watches.push(ctx.command.watch("default-status", r => {
            if (!page.dead)
                page.defaults = Logic.parseDefault(r);
        }));
        readNotes();
    }

    function resetSetting(settingId) {
        page.setKey(settingId, "");
    }

    function value(key) {
        return page.config ? page.config[key] : undefined;
    }

    function readNotes() {
        ctx.command.run("notes", [], r => {
            if (!page.dead)
                page.notesSummary = Logic.notesSummary(r, page.value("notes") || "the notes folder");
        });
    }

    function note(key, text) {
        const n = Object.assign({}, page.notes);
        n[key] = text;
        page.notes = n;
    }

    /// One change; the watched read shows the new value when the file changes.
    function setKey(key, value) {
        if (!ctx || page.workingKey !== "")
            return;
        page.workingKey = key;
        note(key, "");
        const done = r => {
            if (page.dead)
                return;
            page.workingKey = "";
            if (r.error)
                note(key, Logic.failure(r));
            if (key === "notes")
                readNotes();
        };
        if (value === "")
            ctx.command.run("config-reset", [key], done);
        else
            ctx.command.run("config-set", [key, value], done);
    }

    function makeDefault() {
        page.workingKey = "default";
        note("default", "");
        ctx.command.run("default-set", [], r => {
            if (page.dead)
                return;
            page.workingKey = "";
            if (r.error)
                note("default", Logic.failure(r));
        });
    }

    /// A switch row for one true/false setting.
    component Toggle: SwitchRow {
        required property string key
        settingId: key
        highlight: page.highlight
        value: page.value(key) === true
        enabled: page.ready
        onChosen: v => page.setKey(key, Logic.boolArg(v))
    }

    /// A drop-down row for one setting with a few values.
    component Pick: SettingRow {
        id: pick
        required property string key
        property var values: []
        property var names: []
        settingId: key
        highlight: page.highlight
        UqComboBox {
            model: pick.names
            enabled: page.ready
            currentIndex: Logic.indexOf(pick.values, page.value(pick.key))
            onActivated: i => page.setKey(pick.key, pick.values[i])
        }
    }

    headerItems: [
        QQC2.Button {
            text: "Open uQword"
            onClicked: page.ctx.openApp("io.github.asafelobotomy.uqword.desktop")
        }
    ]

    banners: [
        ErrorCard {
            visible: page.configError !== ""
            title: "Couldn't read uQword's settings"
            detail: page.configError
        }
    ]

    SettingsTab {
        title: "Text editor"
        iconName: "io.github.asafelobotomy.uqword"

        SettingsCard {
            title: "Default editor"
            iconName: "accessories-text-editor"
            help: "Which app opens a text, code or Markdown file when you open it from Files."

            SettingRow {
                settingId: "default"
                label: page.defaults && page.defaults.ok ? page.defaults.summary : "Checking…"
                iconName: "emblem-default-symbolic"
                highlight: page.highlight
                QQC2.Button {
                    text: "Make uQword the default"
                    visible: !!page.defaults && page.defaults.ok && !page.defaults.isDefault
                    enabled: page.workingKey === ""
                    onClicked: page.makeDefault()
                }
            }
            UqLabel {
                visible: text !== ""
                text: page.notes["default"] || ""
                color: page.errorColor
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }

        SettingsCard {
            title: "Showing text"
            iconName: "format-text-direction-ltr"
            help: "Font and size are in uQword's own settings (Ctrl+,); by default they follow uQ's monospace font."

            Pick {
                key: "word_wrap"
                label: "Wrap long lines"
                iconName: "format-justify-left"
                values: Logic.WRAP
                names: Logic.WRAP_LABELS
            }
            Toggle { key: "line_numbers"; label: "Line numbers"; iconName: "format-list-ordered" }
            Toggle { key: "highlight_line"; label: "Shade the current line"; iconName: "edit-select-text" }
            Toggle { key: "show_whitespace"; label: "Show spaces, tabs and line ends"; iconName: "format-text-code" }
            Toggle { key: "spell_check"; label: "Check spelling in text and Markdown"; iconName: "tools-check-spelling" }
            Toggle { key: "markdown_preview"; label: "Show Markdown formatted beside the text"; iconName: "view-split-left-right" }
        }

        SettingsCard {
            title: "Typing"
            iconName: "input-keyboard"

            Pick {
                key: "keys"
                label: "Editing keys"
                iconName: "input-keyboard"
                values: Logic.KEYS
                names: Logic.KEYS_LABELS
                HelpTip { tip: "Vim: modes, motions and : commands (Esc, i, :w). nano: Ctrl+K cuts a line, Ctrl+U pastes, Ctrl+O saves." }
            }
            Pick {
                key: "indent"
                label: "Tab key inserts"
                iconName: "format-indent-more"
                values: Logic.INDENT
                names: Logic.INDENT_LABELS
            }
            Pick {
                key: "tab_width"
                label: "Tab width"
                iconName: "format-indent-less"
                values: Logic.TAB_WIDTHS
                names: Logic.TAB_WIDTHS
            }
            Toggle { key: "auto_indent"; label: "Keep the indent on a new line"; iconName: "format-indent-more" }
            Toggle { key: "auto_pairs"; label: "Close brackets and quotes"; iconName: "code-context" }
        }

        SettingsCard {
            title: "Saving"
            iconName: "document-save"

            Toggle { key: "trim_trailing"; label: "Remove spaces at line ends"; iconName: "edit-clear" }
            Toggle { key: "final_newline"; label: "End files with a line break"; iconName: "format-text-direction-ltr" }
            Pick {
                key: "autosave"
                label: "Save by itself"
                iconName: "document-save"
                values: Logic.AUTOSAVE
                names: Logic.AUTOSAVE_LABELS
            }
            Pick {
                key: "startup"
                label: "When uQword starts"
                iconName: "document-open-recent"
                values: Logic.STARTUP
                names: Logic.STARTUP_LABELS
                HelpTip { tip: "Unsaved work is kept as you type, so it comes back after a crash or a logout either way." }
            }
            UqLabel {
                visible: text !== ""
                text: ["keys", "word_wrap", "line_numbers", "highlight_line", "show_whitespace", "spell_check", "markdown_preview", "indent",
                       "tab_width", "auto_indent", "auto_pairs", "trim_trailing", "final_newline", "autosave", "startup"]
                      .map(k => page.notes[k] || "").filter(t => t !== "")[0] || ""
                color: page.errorColor
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }

        SettingsCard {
            title: "Notes"
            iconName: "folder-documents"
            help: "uQword's Notes panel (Ctrl+Shift+N) lists the Markdown and text files in this folder, and saves new notes there."

            SettingRow {
                settingId: "notes"
                label: "Folder"
                iconName: "folder"
                highlight: page.highlight
                QQC2.TextField {
                    id: folder
                    placeholderText: "~/Documents/Notes"
                    text: page.value("notes") || ""
                    Layout.preferredWidth: 220
                    onAccepted: saveFolder.clicked()
                }
                QQC2.Button {
                    id: saveFolder
                    text: "Save"
                    enabled: page.workingKey === "" && Logic.cleanFolder(folder.text) !== null
                             && Logic.cleanFolder(folder.text) !== page.value("notes")
                    onClicked: page.setKey("notes", Logic.cleanFolder(folder.text))
                }
            }
            UqLabel {
                text: page.notes["notes"] || page.notesSummary
                color: page.notes["notes"] ? page.errorColor : page.mutedColor
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }
    }
}
