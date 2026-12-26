#include "notes.h"

#include "config.h"
#include "fileio.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>
#include <QRegularExpression>
#include <algorithm>

namespace uqword {

QString expandHome(const QString &path)
{
    if (path == QLatin1String("~"))
        return QDir::homePath();
    if (path.startsWith(QLatin1String("~/")))
        return QDir::homePath() + path.mid(1);
    return path;
}

static QString headOf(const QString &path, qint64 bytes)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.read(bytes));
}

QString titleOf(const QString &text)
{
    for (const QString &raw : text.split(u'\n')) {
        QString line = raw.trimmed();
        if (line.isEmpty() || line == QLatin1String("---"))
            continue;
        if (line.startsWith(u'#'))
            line = line.mid(line.indexOf(QRegularExpression(QStringLiteral("[^#]")))).trimmed();
        if (line.isEmpty())
            continue;
        return line.size() > 80 ? line.left(79) + u'…' : line;
    }
    return {};
}

static QString snippetOf(const QString &text, const QString &title)
{
    QString s;
    bool skippedTitle = false;
    for (const QString &raw : text.split(u'\n')) {
        const QString line = raw.trimmed();
        if (line.isEmpty())
            continue;
        if (!skippedTitle && line.contains(title)) {
            skippedTitle = true;
            continue;
        }
        s += (s.isEmpty() ? QString() : QStringLiteral(" ")) + line;
        if (s.size() > 140)
            break;
    }
    return s.size() > 140 ? s.left(139) + u'…' : s;
}

static QList<QFileInfo> noteFiles(const QString &folder)
{
    QDir dir(expandHome(folder));
    QList<QFileInfo> files = dir.entryInfoList({"*.md", "*.markdown", "*.txt"},
                                               QDir::Files | QDir::Readable, QDir::Time);
    return files;
}

static QJsonObject describe(const QFileInfo &fi, const QString &head)
{
    QString title = titleOf(head);
    if (title.isEmpty())
        title = fi.completeBaseName();
    return {{"path", fi.absoluteFilePath()},
            {"name", fi.fileName()},
            {"title", title},
            {"snippet", snippetOf(head, title)},
            {"modified", double(fi.lastModified().toMSecsSinceEpoch())}};
}

QJsonArray listNotes(const QString &folder, int limit)
{
    QJsonArray out;
    for (const QFileInfo &fi : noteFiles(folder)) {
        if (out.size() >= limit)
            break;
        out.append(describe(fi, headOf(fi.absoluteFilePath(), 4096)));
    }
    return out;
}

QJsonArray searchNotes(const QString &folder, const QString &query, int limit)
{
    const QStringList words = query.toLower().split(u' ', Qt::SkipEmptyParts);
    if (words.isEmpty())
        return listNotes(folder, limit);
    QJsonArray out;
    for (const QFileInfo &fi : noteFiles(folder)) {
        if (out.size() >= limit)
            break;
        const QString text = headOf(fi.absoluteFilePath(), 1024 * 1024);
        const QString hay = (fi.fileName() + u'\n' + text).toLower();
        if (std::all_of(words.begin(), words.end(), [&](const QString &w) { return hay.contains(w); }))
            out.append(describe(fi, text.left(4096)));
    }
    return out;
}

QString newNotePath(const QString &folder, const QString &titleIn)
{
    QString title = titleIn;
    title.replace(QRegularExpression(QStringLiteral("[/\\\\\\x00-\\x1f]")), QStringLiteral(" "));
    title = title.simplified();
    while (title.startsWith(u'.'))
        title.remove(0, 1);
    if (title.size() > 80)
        title.truncate(80);
    if (title.isEmpty())
        title = QStringLiteral("Note");
    const QString dir = expandHome(folder);
    QString path = dir + u'/' + title + QStringLiteral(".md");
    for (int n = 2; QFileInfo::exists(path); ++n)
        path = dir + u'/' + title + QStringLiteral(" %1.md").arg(n);
    return path;
}

QString createNote(const QString &titleIn)
{
    const QString title = titleIn.trimmed().isEmpty() ? QStringLiteral("New note") : titleIn.trimmed();
    const QString path = newNotePath(Config().text(QStringLiteral("notes")), title);
    SaveOptions opt;
    if (!writeText(path, QStringLiteral("# %1\n\n").arg(QFileInfo(path).completeBaseName()), opt).isEmpty())
        return {};
    return path;
}

QString noteLinkAt(const QString &line, int column)
{
    const int open = int(line.lastIndexOf(QLatin1String("[["), qBound(0, column, int(line.size()))));
    if (open < 0)
        return {};
    const int close = int(line.indexOf(QLatin1String("]]"), open + 2));
    if (close < 0 || column > close + 2 || line.mid(open + 2, close - open - 2).contains(QLatin1String("[[")))
        return {};
    QString title = line.mid(open + 2, close - open - 2);
    title = title.section(u'|', 0, 0).section(u'#', 0, 0);
    return title.simplified();
}

QString findNote(const QStringList &folders, const QString &title)
{
    const QString want = title.simplified();
    if (want.isEmpty())
        return {};
    for (int byTitle = 0; byTitle < 2; ++byTitle) {
        for (const QString &folder : folders) {
            for (const QFileInfo &fi : noteFiles(expandHome(folder))) {
                const QString has = byTitle ? titleOf(headOf(fi.absoluteFilePath(), 4096)) : fi.completeBaseName();
                if (has.compare(want, Qt::CaseInsensitive) == 0)
                    return fi.absoluteFilePath();
            }
        }
    }
    return {};
}

QString createNoteIn(const QString &folder, const QString &title)
{
    if (title.simplified().isEmpty() || !QDir().mkpath(expandHome(folder)))
        return {};
    const QString path = newNotePath(folder, title);
    SaveOptions opt;
    if (!writeText(path, QStringLiteral("# %1\n\n").arg(QFileInfo(path).completeBaseName()), opt).isEmpty())
        return {};
    return path;
}

} // namespace uqword
