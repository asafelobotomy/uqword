#include "fileio.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStringDecoder>
#include <QStringEncoder>

namespace uqword {

static QString detectEol(const QString &t)
{
    qsizetype crlf = 0, lf = 0, cr = 0;
    for (qsizetype i = 0; i < t.size(); ++i) {
        const QChar c = t.at(i);
        if (c == u'\r') {
            if (i + 1 < t.size() && t.at(i + 1) == u'\n') {
                ++crlf;
                ++i;
            } else {
                ++cr;
            }
        } else if (c == u'\n') {
            ++lf;
        }
    }
    if (crlf > lf && crlf >= cr)
        return QStringLiteral("CRLF");
    if (cr > lf && cr > crlf)
        return QStringLiteral("CR");
    return QStringLiteral("LF");
}

static QString toLf(QString t)
{
    t.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    t.replace(u'\r', u'\n');
    return t;
}

Loaded decodeText(const QByteArray &data, bool force)
{
    Loaded out;
    QString text;
    if (data.startsWith("\xEF\xBB\xBF")) {
        out.encoding = QStringLiteral("UTF-8 BOM");
        text = QString::fromUtf8(data.mid(3));
    } else if (data.startsWith("\xFF\xFE") || data.startsWith("\xFE\xFF")) {
        const bool le = data.startsWith("\xFF\xFE");
        out.encoding = le ? QStringLiteral("UTF-16LE") : QStringLiteral("UTF-16BE");
        QStringDecoder dec(le ? QStringConverter::Utf16LE : QStringConverter::Utf16BE);
        text = dec(data.mid(2));
    } else {
        if (!force && data.left(8192).contains('\0')) {
            out.binary = true;
            out.encoding = QStringLiteral("UTF-8");
            out.eol = QStringLiteral("LF");
            return out;
        }
        QStringDecoder utf8(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
        text = utf8(data);
        if (utf8.hasError()) {
            out.encoding = QStringLiteral("ISO-8859-1");
            text = QString::fromLatin1(data);
        } else {
            out.encoding = QStringLiteral("UTF-8");
        }
    }
    out.eol = detectEol(text);
    out.text = toLf(text);
    return out;
}

Loaded readText(const QString &path, bool force)
{
    Loaded out;
    QFileInfo info(path);
    if (!info.exists()) {
        // A new file: opening it starts an empty document that saves there.
        out.encoding = QStringLiteral("UTF-8");
        out.eol = QStringLiteral("LF");
        return out;
    }
    if (info.isDir()) {
        out.error = QStringLiteral("%1 is a folder").arg(path);
        return out;
    }
    if (info.size() > kMaxFileBytes) {
        out.error = QStringLiteral("%1 is too big to edit (%2 MB; uQword opens up to %3 MB)")
                        .arg(path).arg(info.size() / (1024 * 1024)).arg(kMaxFileBytes / (1024 * 1024));
        return out;
    }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        out.error = QStringLiteral("can't read %1: %2").arg(path, f.errorString());
        return out;
    }
    out = decodeText(f.readAll(), force);
    out.readOnly = !info.isWritable();
    return out;
}

QString prepareText(const QString &textIn, const SaveOptions &opt)
{
    QString text = textIn;
    if (opt.trimTrailing) {
        QStringList lines = text.split(u'\n');
        for (QString &l : lines) {
            qsizetype end = l.size();
            while (end > 0 && (l.at(end - 1) == u' ' || l.at(end - 1) == u'\t'))
                --end;
            l.truncate(end);
        }
        text = lines.join(u'\n');
    }
    if (opt.finalNewline && !text.isEmpty() && !text.endsWith(u'\n'))
        text.append(u'\n');
    if (opt.eol == QLatin1String("CRLF"))
        text.replace(QStringLiteral("\n"), QStringLiteral("\r\n"));
    else if (opt.eol == QLatin1String("CR"))
        text.replace(u'\n', u'\r');
    return text;
}

QByteArray encodeText(const QString &text, const QString &encoding)
{
    if (encoding == QLatin1String("UTF-8 BOM"))
        return QByteArray("\xEF\xBB\xBF") + text.toUtf8();
    if (encoding == QLatin1String("UTF-16LE") || encoding == QLatin1String("UTF-16BE")) {
        QStringEncoder enc(encoding == QLatin1String("UTF-16LE") ? QStringConverter::Utf16LE
                                                                 : QStringConverter::Utf16BE,
                           QStringConverter::Flag::WriteBom);
        return enc(text);
    }
    if (encoding == QLatin1String("ISO-8859-1")) {
        // Characters Latin-1 can't hold would be lost: write UTF-8 instead of "?".
        for (const QChar c : text)
            if (c.unicode() > 0xff)
                return text.toUtf8();
        return text.toLatin1();
    }
    return text.toUtf8();
}

QString writeText(const QString &pathIn, const QString &text, const SaveOptions &opt)
{
    QFileInfo info(pathIn);
    const QString path = info.isSymLink() ? info.symLinkTarget() : pathIn;
    QFileInfo target(path);
    const bool existed = target.exists();
    const QFile::Permissions perms = existed ? target.permissions() : QFile::Permissions();
    if (!QDir().mkpath(target.absolutePath()))
        return QStringLiteral("can't make the folder %1").arg(target.absolutePath());
    QSaveFile f(path);
    // Written beside the file and swapped in, so a failed save never leaves half a file. Where
    // the folder itself can't be written (a file you may change in a folder you may not), the
    // file is written in place instead of failing.
    f.setDirectWriteFallback(true);
    if (!f.open(QIODevice::WriteOnly))
        return QStringLiteral("can't write %1: %2").arg(path, f.errorString());
    f.write(encodeText(prepareText(text, opt), opt.encoding));
    if (!f.commit())
        return QStringLiteral("can't write %1: %2").arg(path, f.errorString());
    if (existed)
        QFile::setPermissions(path, perms);
    return {};
}

} // namespace uqword
