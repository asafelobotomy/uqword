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

/// The note a `[[link]]` names when `column` of `line` is inside one, else "". "[[Title|shown]]"
/// and "[[Title#part]]" name "Title".
QString noteLinkAt(const QString &line, int column);

/// The file a note link leads to: looking in `folders` in order, a .md, .markdown or .txt file
/// called `title` (capitals don't matter), else one whose own title (its first heading) is. ""
/// when there is none.
QString findNote(const QStringList &folders, const QString &title);

/// Makes the note a link names in `folder`, starting with its heading; its path, or "".
QString createNoteIn(const QString &folder, const QString &title);

} // namespace uqword
