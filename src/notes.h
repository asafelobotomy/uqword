// The Notes panel: Markdown notes in one folder (~/Documents/Notes by default), newest first,
// each with its title (the first heading, else the file name) and the start of its text.
#pragma once

#include <QJsonArray>
#include <QString>

namespace uqword {

/// "~/x" -> "$HOME/x"; anything else as given.
QString expandHome(const QString &path);

/// `[{path, name, title, snippet, modified (ms since epoch)}]`, newest first. Only .md, .markdown
/// and .txt files directly in `folder`; at most `limit`.
QJsonArray listNotes(const QString &folder, int limit = 500);

/// Notes whose title or text contains every word of `query` (case-insensitive), newest first.
QJsonArray searchNotes(const QString &folder, const QString &query, int limit = 200);

/// The title a note's text gives: its first "# heading", else its first non-empty line, cut to
/// 80 characters. Empty when the text has none.
QString titleOf(const QString &text);

/// A free path for a new note called `title` in `folder`: "Shopping list.md", then
/// "Shopping list 2.md"... Slashes and control characters are taken out.
QString newNotePath(const QString &folder, const QString &title);

/// Makes an empty note called `title` ("New note" when empty) in the configured notes folder,
/// starting with its heading; its path, or "" when it can't.
QString createNote(const QString &title);

} // namespace uqword
