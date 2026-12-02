#include "textops.h"

namespace uqword {

QRegularExpression patternFor(const QString &query, const FindOptions &opt, QString *error)
{
    if (query.isEmpty())
        return QRegularExpression(QStringLiteral("(?!)")); // never matches
    QString p = opt.regex ? query : QRegularExpression::escape(query);
    if (opt.wholeWord)
        p = QStringLiteral("\\b(?:%1)\\b").arg(p);
    QRegularExpression::PatternOptions o = QRegularExpression::UseUnicodePropertiesOption;
    if (!opt.caseSensitive)
        o |= QRegularExpression::CaseInsensitiveOption;
    if (opt.regex)
        o |= QRegularExpression::MultilineOption;
    QRegularExpression re(p, o);
    if (!re.isValid() && error)
        *error = re.errorString();
    return re;
}

QList<Match> findAll(const QString &text, const QString &query, const FindOptions &opt, int limit)
{
    QList<Match> out;
    const QRegularExpression re = patternFor(query, opt);
    if (!re.isValid() || query.isEmpty())
        return out;
    auto it = re.globalMatch(text);
    while (it.hasNext() && out.size() < limit) {
        const auto m = it.next();
        if (m.capturedLength() > 0)
            out.append({m.capturedStart(), m.capturedLength()});
    }
    return out;
}

Match findNext(const QString &text, const QString &query, const FindOptions &opt, qsizetype from,
               bool backward)
{
    const QList<Match> all = findAll(text, query, opt);
    if (all.isEmpty())
        return {-1, 0};
    if (!backward) {
        for (const Match &m : all)
            if (m.start >= from)
                return m;
        return all.first();
    }
    for (qsizetype i = all.size() - 1; i >= 0; --i)
        if (all.at(i).start < from)
            return all.at(i);
    return all.last();
}

QString expandReplacement(const QRegularExpressionMatch &m, const QString &replacement, bool regex)
{
    if (!regex)
        return replacement;
    QString out;
    for (qsizetype i = 0; i < replacement.size(); ++i) {
        const QChar c = replacement.at(i);
        if ((c == u'\\' || c == u'$') && i + 1 < replacement.size()) {
            const QChar n = replacement.at(i + 1);
            if (n.isDigit()) {
                out += m.captured(n.digitValue());
                ++i;
                continue;
            }
            if (c == u'\\') {
                if (n == u'n')
                    out += u'\n';
                else if (n == u't')
                    out += u'\t';
                else
                    out += n;
                ++i;
                continue;
            }
        }
        out += c;
    }
    return out;
}

QString replaceAll(const QString &text, const QString &query, const QString &replacement,
                   const FindOptions &opt, int *count)
{
    int n = 0;
    const QRegularExpression re = patternFor(query, opt);
    if (!re.isValid() || query.isEmpty()) {
        if (count)
            *count = 0;
        return text;
    }
    QString out;
    qsizetype last = 0;
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        const auto m = it.next();
        if (m.capturedLength() == 0)
            continue;
        out += QStringView(text).mid(last, m.capturedStart() - last);
        out += expandReplacement(m, replacement, opt.regex);
        last = m.capturedEnd();
        ++n;
    }
    out += QStringView(text).mid(last);
    if (count)
        *count = n;
    return out;
}

} // namespace uqword
