// Find and replace over a document's text. Pure: the editor passes its text and applies the
// result, so the tests run without a window.
#pragma once

#include <QList>
#include <QRegularExpression>
#include <QString>

namespace uqword {

struct FindOptions {
    bool caseSensitive = false;
    bool wholeWord = false;
    bool regex = false;
};

struct Match {
    qsizetype start = 0;
    qsizetype length = 0;
    bool operator==(const Match &o) const { return start == o.start && length == o.length; }
};

/// The expression a query means. Invalid when the query is an invalid regular expression
/// (`error` says why) or empty.
QRegularExpression patternFor(const QString &query, const FindOptions &opt, QString *error = nullptr);

/// Every match, in order, at most `limit` (empty matches are skipped).
QList<Match> findAll(const QString &text, const QString &query, const FindOptions &opt,
                     int limit = 100000);

/// The next match at or after `from` (before `from` when `backward`), wrapping round the text.
/// `{-1, 0}` when there is none.
Match findNext(const QString &text, const QString &query, const FindOptions &opt, qsizetype from,
               bool backward);

/// What one match becomes: `replacement` with \1..\9 (or $1..$9) and \n, \t filled in for a
/// regular expression, else as typed.
QString expandReplacement(const QRegularExpressionMatch &m, const QString &replacement, bool regex);

/// `text` with every match replaced; `count` gets how many.
QString replaceAll(const QString &text, const QString &query, const QString &replacement,
                   const FindOptions &opt, int *count);

} // namespace uqword
