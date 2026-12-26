#include "config.h"

#include <QDir>

namespace uqword {

const QList<Key> &keys()
{
    static const QList<Key> all = {
        {"font_family", "text", QString(), {}, QStringLiteral("^[^\\x00-\\x1f,;]{0,80}$"),
         "Font for the text; empty means uQ's monospace font."},
        {"font_size", "text", QString(), {}, QStringLiteral("^(|[6-9]|[1-3][0-9]|4[0-8])$"),
         "Text size in points (6 to 48); empty means uQ's size."},
        {"tab_width", "choice", QStringLiteral("4"), {"2", "4", "8"}, {},
         "How many columns a tab takes."},
        {"indent", "choice", QStringLiteral("spaces"), {"spaces", "tabs"}, {},
         "What the Tab key inserts: spaces up to the tab width, or a tab."},
        {"word_wrap", "choice", QStringLiteral("auto"), {"auto", "on", "off"}, {},
         "Wrap long lines: auto wraps prose (text, Markdown) and leaves code unwrapped."},
        {"line_numbers", "bool", true, {}, {}, "Show line numbers beside the text."},
        {"highlight_line", "bool", true, {}, {}, "Shade the line the cursor is on."},
        {"show_whitespace", "bool", false, {}, {}, "Show spaces as dots, tabs as arrows and line ends as ¶."},
        {"spell_check", "bool", true, {}, {}, "Mark misspelt words in text, Markdown and documents (not in code)."},
        {"spell_language", "text", QString(), {}, QStringLiteral("^(|[A-Za-z]{2,3}(_[A-Za-z]{2,4})?)$"),
         "Dictionary for the spell check, such as en_GB; empty means your system's language."},
        {"keys", "choice", QStringLiteral("standard"), {"standard", "vim", "nano"}, {},
         "Editing keys: standard, Vim's (modes, motions, : commands) or nano's (^K cut, ^U paste, ^O save)."},
        {"auto_indent", "bool", true, {}, {}, "Start a new line at the indent of the one above."},
        {"auto_pairs", "bool", true, {}, {}, "Close brackets and quotes as you type them."},
        {"markdown_preview", "bool", true, {}, {}, "Show Markdown files formatted beside the text."},
        {"trim_trailing", "bool", false, {}, {}, "Remove spaces at the ends of lines when saving."},
        {"final_newline", "bool", true, {}, {}, "End the file with a line break when saving."},
        {"startup", "choice", QStringLiteral("previous"), {"previous", "blank"}, {},
         "On start: reopen the files and unsaved new documents you had open, or a blank page."},
        {"autosave", "choice", QStringLiteral("off"), {"off", "leave", "pause"}, {},
         "Save files by themselves: when you switch tab or window, or after a pause in typing."},
        {"notes", "text", QStringLiteral("~/Documents/Notes"), {},
         QStringLiteral("^~?/[^\\x00-\\x1f]{0,511}$"),
         "Folder the Notes panel lists and saves new notes in."},
    };
    return all;
}

const Key *findKey(const QString &name) { return uqsettings::find(keys(), name); }

QString configPath() { return uqsettings::configPath("UQWORD_CONFIG", QStringLiteral("uqword")); }

} // namespace uqword
