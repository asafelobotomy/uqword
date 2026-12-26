#include "foldersearch.h"

#include <QDir>
#include <QFile>
#include <QStringDecoder>

namespace uqword {

namespace {
constexpr qint64 kBiggest = 2 * 1024 * 1024; // a file past this isn't read
constexpr int kDeepest = 12;
constexpr int kMostFiles = 20000;

bool skippedFolder(const QString &name)
{
    return name.startsWith(u'.') || name == QLatin1String("node_modules") || name == QLatin1String("__pycache__");
}

// The line cut to what fits a row, with the place found still in it.
QString shown(const QString &line, int column, int length)
{
    const int from = column > 120 ? column - 40 : 0;
    QString out = line.mid(from, 200 + length);
    if (from > 0)
        out.prepend(u'…');
    if (from + 200 + length < line.size())
        out.append(u'…');
    return out;
}

void searchFile(const QString &path, const QString &name, const QString &query, Qt::CaseSensitivity cs,
                int limit, FolderSearchResult *out)
{
    QFile f(path);
    if (f.size() > kBiggest || !f.open(QIODevice::ReadOnly))
        return;
    const QByteArray data = f.readAll();
    if (data.left(8192).contains('\0'))
        return; // not text
    ++out->files;
    QStringDecoder decode(QStringDecoder::Utf8);
    const QString text = decode(data);
    int lineNo = 0;
    for (qsizetype start = 0; start <= text.size();) {
        qsizetype end = text.indexOf(u'\n', start);
        if (end < 0)
            end = text.size();
        ++lineNo;
        const QStringView line = QStringView(text).mid(start, end - start);
        const qsizetype at = line.indexOf(query, 0, cs);
        if (at >= 0) {
            if (out->matches.size() >= limit) {
                out->more = true;
                return;
            }
            out->matches.append({path, name, lineNo, int(at), shown(line.toString().remove(u'\r'), int(at), int(query.size()))});
        }
        start = end + 1;
    }
}

void walk(const QDir &root, const QString &folder, int depth, const QString &query, Qt::CaseSensitivity cs,
          int limit, const std::atomic<bool> *stop, FolderSearchResult *out)
{
    const QFileInfoList entries = QDir(folder).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot,
                                                             QDir::Name | QDir::DirsLast | QDir::IgnoreCase);
    for (const QFileInfo &e : entries) {
        if ((stop && stop->load()) || out->more || out->files >= kMostFiles)
            return;
        if (e.isDir()) {
            if (!e.isSymLink() && depth < kDeepest && !skippedFolder(e.fileName()))
                walk(root, e.filePath(), depth + 1, query, cs, limit, stop, out);
        } else if (e.isFile() && !e.fileName().startsWith(u'.')) {
            searchFile(e.filePath(), root.relativeFilePath(e.filePath()), query, cs, limit, out);
        }
    }
}
} // namespace

FolderSearchResult searchFolder(const QString &folder, const QString &query, bool caseSensitive, int limit,
                                const std::atomic<bool> *stop)
{
    FolderSearchResult out;
    if (query.isEmpty() || folder.isEmpty() || !QDir(folder).exists())
        return out;
    walk(QDir(folder), folder, 0, query, caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive, limit, stop, &out);
    return out;
}

} // namespace uqword
