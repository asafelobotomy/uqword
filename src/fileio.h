// Reading and writing a document's file: the encoding and line endings it came with are kept,
// so saving changes only what was edited. Text in the editor always uses "\n".
#pragma once

#include <QString>

namespace uqword {

/// Files bigger than this aren't opened (the editor would crawl).
inline constexpr qint64 kMaxFileBytes = 64ll * 1024 * 1024;

struct Loaded {
    QString text;         // with "\n" line endings
    QString encoding;     // "UTF-8", "UTF-8 BOM", "UTF-16LE", "UTF-16BE" or "ISO-8859-1"
    QString eol;          // "LF", "CRLF" or "CR"
    bool binary = false;  // looks like a binary file (has NUL bytes); text is empty then
    bool readOnly = false;
    QString error;        // set when nothing could be read
};

/// Reads `path`. A file with NUL bytes is reported as binary unless `force`.
Loaded readText(const QString &path, bool force = false);
/// The same from bytes already in memory (tests, drafts).
Loaded decodeText(const QByteArray &data, bool force = false);

struct SaveOptions {
    QString encoding = QStringLiteral("UTF-8");
    QString eol = QStringLiteral("LF");
    bool trimTrailing = false;
    bool finalNewline = true;
};

/// `text` as it will be written: trailing spaces trimmed, a final line break, line endings.
QString prepareText(const QString &text, const SaveOptions &opt);
QByteArray encodeText(const QString &text, const QString &encoding);

/// Writes all-or-nothing (a symlink's target is written; the old permissions are kept). Returns
/// an error message, or an empty string when it was saved.
QString writeText(const QString &path, const QString &text, const SaveOptions &opt);

} // namespace uqword
