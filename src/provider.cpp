#include "provider.h"

#include "config.h"
#include "notes.h"
#include "session.h"

#include <QCoreApplication>
#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMetaType>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTimer>

namespace uqword {

/// One launcher row: (id, title, subtitle, icon, actions as a JSON list, score 0-1).
struct Row {
    QString id, title, subtitle, icon, actions;
    double score = 0;
};

} // namespace uqword

Q_DECLARE_METATYPE(uqword::Row)

QDBusArgument &operator<<(QDBusArgument &a, const uqword::Row &r)
{
    a.beginStructure();
    a << r.id << r.title << r.subtitle << r.icon << r.actions << r.score;
    a.endStructure();
    return a;
}

const QDBusArgument &operator>>(const QDBusArgument &a, uqword::Row &r)
{
    a.beginStructure();
    a >> r.id >> r.title >> r.subtitle >> r.icon >> r.actions >> r.score;
    a.endStructure();
    return a;
}

namespace uqword {

static const char *kBusName = "io.github.asafelobotomy.uqword.Launcher";
static const QString kOpen = QStringLiteral(R"(["Open"])");

static QString tilde(const QString &path)
{
    const QString home = QDir::homePath();
    return path.startsWith(home + u'/') ? u'~' + path.mid(home.size()) : path;
}

class Provider : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.uq.Launcher1.Provider")
public:
    explicit Provider(QObject *parent) : QDBusAbstractAdaptor(parent)
    {
        m_idle.setSingleShot(true);
        m_idle.setInterval(60 * 1000);
        connect(&m_idle, &QTimer::timeout, qApp, &QCoreApplication::quit);
        m_idle.start();
    }

public slots:
    QList<uqword::Row> Search(const QString &query)
    {
        m_idle.start();
        const QString q = query.trimmed();
        QList<Row> rows;
        if (q.size() < 2)
            return rows;
        const QString folder = Config().text(QStringLiteral("notes"));
        for (const QJsonValue &v : searchNotes(folder, q, 8)) {
            const QJsonObject n = v.toObject();
            const QString title = n.value("title").toString();
            rows.append({QStringLiteral("open:") + n.value("path").toString(), title.isEmpty() ? n.value("name").toString() : title,
                         QStringLiteral("Note · ") + n.value("snippet").toString().left(120),
                         QStringLiteral("text-markdown"), kOpen,
                         title.startsWith(q, Qt::CaseInsensitive) ? 0.7 : 0.45});
        }
        for (const QString &path : Session().recent()) {
            const QFileInfo fi(path);
            if (!fi.fileName().contains(q, Qt::CaseInsensitive) || rows.size() >= 16)
                continue;
            if (std::any_of(rows.cbegin(), rows.cend(), [&](const Row &r) { return r.id.mid(5) == path; }))
                continue;
            rows.append({QStringLiteral("open:") + path, fi.fileName(),
                         QStringLiteral("Recent in uQword · ") + tilde(fi.absolutePath()),
                         QStringLiteral("text-x-generic"), kOpen,
                         fi.fileName().startsWith(q, Qt::CaseInsensitive) ? 0.6 : 0.4});
        }
        rows.append({QStringLiteral("new:") + q.left(80), QStringLiteral("New note: %1").arg(q.left(80)),
                     QStringLiteral("In uQword, saved in %1").arg(folder),
                     QStringLiteral("io.github.asafelobotomy.uqword"),
                     QStringLiteral(R"(["Create"])"), 0.1});
        return rows;
    }

    void Activate(const QString &id, const QString &action)
    {
        Q_UNUSED(action)
        m_idle.start();
        const QString app = QCoreApplication::applicationFilePath();
        // The path or title goes to uQword as one argument after "--", never through a shell.
        if (id.startsWith(QLatin1String("open:"))) {
            const QFileInfo fi(id.mid(5));
            if (fi.isAbsolute() && fi.isFile())
                QProcess::startDetached(app, {QStringLiteral("--"), fi.absoluteFilePath()});
        } else if (id.startsWith(QLatin1String("new:")) && id.size() > 4) {
            QProcess::startDetached(app, {QStringLiteral("--new-note"), id.mid(4)});
        }
    }

private:
    QTimer m_idle;
};

int runProvider(int argc, char **argv)
{
    QCoreApplication core(argc, argv);
    qDBusRegisterMetaType<Row>();
    qDBusRegisterMetaType<QList<Row>>();
    QObject root;
    new Provider(&root);
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(QStringLiteral("/org/uq/Launcher1"), &root)
            || !bus.registerService(QLatin1String(kBusName))) {
        qWarning().noquote() << QStringLiteral("uqword provider: can't take %1 on the session bus: %2")
                                    .arg(QLatin1String(kBusName), bus.lastError().message());
        return 1;
    }
    return QCoreApplication::exec();
}

} // namespace uqword

#include "provider.moc"
