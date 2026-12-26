// Rich text documents as OpenDocument text (.odt, what LibreOffice writes): read into HTML that
// QTextDocument takes (paragraphs, headings, lists, tables, links, and the bold, italic,
// underline, strike-through, font, size, colour, highlight and alignment of each piece), and
// written by Qt's own ODF writer.
#pragma once

#include <QString>
#include <QStringList>

class QTextDocument;

namespace uqword {

/// Whether a path is a rich text document by its name (.odt, .fodt is not read).
bool isRichPath(const QString &path);

/// An .odt file as HTML; `error` says why when it returns "".
QString readOdt(const QString &path, QString *error);

/// What an .odt file holds that readOdt leaves out, so that saving it from here would drop it:
/// any of "pictures", "drawings", "footnotes", "comments", "changes" (tracked changes) and
/// "headers" (page headers and footers), in that order. Empty for a file uQword wrote.
QStringList odtLosses(const QString &path);

/// `doc` as .odt, or as .html when the path ends .html/.htm. "" when saved, else why not.
QString writeRich(const QString &path, QTextDocument *doc);

} // namespace uqword
