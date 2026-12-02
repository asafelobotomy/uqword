// Rich text documents as OpenDocument text (.odt, what LibreOffice writes): read into HTML that
// QTextDocument takes (paragraphs, headings, lists, tables, links, and the bold, italic,
// underline, strike-through, font, size, colour, highlight and alignment of each piece), and
// written by Qt's own ODF writer.
#pragma once

#include <QString>

class QTextDocument;

namespace uqword {

/// Whether a path is a rich text document by its name (.odt, .fodt is not read).
bool isRichPath(const QString &path);

/// An .odt file as HTML; `error` says why when it returns "".
QString readOdt(const QString &path, QString *error);

/// `doc` as .odt, or as .html when the path ends .html/.htm. "" when saved, else why not.
QString writeRich(const QString &path, QTextDocument *doc);

} // namespace uqword
