#include "session.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QRegularExpression>
#include <QSet>
#include <QUuid>

namespace uqword {

QString stateDir()
{
    const QString env = qEnvironmentVariable("UQWORD_STATE");
    if (!env.isEmpty())
        return env;
    QString base = qEnvironmentVariable("XDG_STATE_HOME");
    if (!QDir::isAbsolutePath(base))
        base = QDir::homePath() + QStringLiteral("/.local/state");
    return base + QStringLiteral("/uqword");
}

Session::Session(QString dir) : m_dir(std::move(dir)) {}

static QJsonDocument readJson(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > 4 * 1024 * 1024)
        return {};
    return QJsonDocument::fromJson(f.readAll());
}

static QString writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return f.errorString();
    f.write(data);
    return f.commit() ? QString() : f.errorString();
}

static bool safeDraftName(const QString &name)
{
    static const QRegularExpression ok(QStringLiteral("^[A-Za-z0-9-]{1,64}$"));
    return ok.match(name).hasMatch();
}

QJsonObject Session::load() const
{
    const QJsonObject in = readJson(m_dir + QStringLiteral("/session.json")).object();
    QJsonArray docs;
    for (const QJsonValue &v : in.value("docs").toArray()) {
        QJsonObject d = v.toObject();
        const QString draft = d.value("draft").toString();
        if (!draft.isEmpty()) {
            if (!safeDraftName(draft))
                continue;
            QFile f(m_dir + QStringLiteral("/drafts/") + draft + QStringLiteral(".txt"));
            if (!f.open(QIODevice::ReadOnly))
                continue;
            d.insert("text", QString::fromUtf8(f.readAll()));
        } else if (d.value("path").toString().isEmpty()) {
            continue;
        }
        docs.append(d);
    }
    return {{"docs", docs}, {"current", in.value("current").toInt()}};
}

QString Session::save(const QJsonArray &docsIn, int current) const
{
    QJsonArray docs;
    QSet<QString> keep;
    for (const QJsonValue &v : docsIn) {
        QJsonObject d = v.toObject();
        // A new document's text, or a file's unsaved edits, goes to a draft file beside it.
        if (d.value("path").toString().isEmpty() && !d.contains("text"))
            continue;
        if (d.contains("text")) {
            QString draft = d.value("draft").toString();
            if (!safeDraftName(draft))
                draft = QUuid::createUuid().toString(QUuid::WithoutBraces);
            const QString e = writeFile(m_dir + QStringLiteral("/drafts/") + draft + QStringLiteral(".txt"),
                                        d.value("text").toString().toUtf8());
            if (!e.isEmpty())
                return QStringLiteral("can't keep a draft: %1").arg(e);
            d.insert("draft", draft);
            keep.insert(draft + QStringLiteral(".txt"));
        }
        d.remove("text");
        docs.append(d);
    }
    QDir drafts(m_dir + QStringLiteral("/drafts"));
    for (const QString &f : drafts.entryList({"*.txt"}, QDir::Files))
        if (!keep.contains(f))
            drafts.remove(f);
    const QJsonObject out{{"docs", docs}, {"current", current}};
    const QString e = writeFile(m_dir + QStringLiteral("/session.json"), QJsonDocument(out).toJson());
    return e.isEmpty() ? QString() : QStringLiteral("can't save the session: %1").arg(e);
}

QStringList Session::recent() const
{
    QStringList out;
    for (const QJsonValue &v : readJson(m_dir + QStringLiteral("/recent.json")).array()) {
        const QString p = v.toString();
        if (!p.isEmpty() && QFileInfo::exists(p) && !out.contains(p))
            out.append(p);
    }
    return out.mid(0, 15);
}

void Session::addRecent(const QString &path) const
{
    if (path.isEmpty())
        return;
    QStringList list = recent();
    list.removeAll(path);
    list.prepend(path);
    writeFile(m_dir + QStringLiteral("/recent.json"),
              QJsonDocument(QJsonArray::fromStringList(list.mid(0, 15))).toJson());
}

void Session::clearRecent() const
{
    QFile::remove(m_dir + QStringLiteral("/recent.json"));
}

} // namespace uqword
