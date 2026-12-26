#include "instance.h"

#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QLocalSocket>
#include <unistd.h>

namespace uqword {

// How long a running window may take to answer. UQWORD_ANSWER_MS: tests shorten it.
static const int kAnswerMs = qEnvironmentVariableIsSet("UQWORD_ANSWER_MS") ? qEnvironmentVariableIntValue("UQWORD_ANSWER_MS") : 30000;

QString socketPath()
{
    const QString env = qEnvironmentVariable("UQWORD_SOCKET");
    if (!env.isEmpty())
        return env;
    const QString run = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (QDir::isAbsolutePath(run))
        return run + QStringLiteral("/uqword.sock");
    return QStringLiteral("/tmp/uqword-%1.sock").arg(getuid());
}

bool forwardToRunning(const QStringList &files, int line, bool wait)
{
    QLocalSocket s;
    s.connectToServer(socketPath());
    if (!s.waitForConnected(500))
        return false;
    QByteArray data;
    QDataStream out(&data, QIODevice::WriteOnly);
    out << files << qint32(line) << wait;
    s.write(data);
    if (!s.waitForBytesWritten(1000))
        return false;
    // The window answers one byte once it has the files. It took the connection, so it runs:
    // a window busy with a large file gets time to answer before a second one is opened.
    if (!s.waitForReadyRead(kAnswerMs) || s.read(1) != "k")
        return false;
    // Then, for --wait, a "d" (or the window going away) when the files are closed.
    while (wait && s.state() == QLocalSocket::ConnectedState && s.bytesAvailable() == 0)
        s.waitForReadyRead(-1);
    return true;
}

InstanceServer::InstanceServer(QObject *parent) : QObject(parent)
{
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *c = m_server.nextPendingConnection()) {
            connect(c, &QLocalSocket::disconnected, c, &QObject::deleteLater);
            connect(c, &QLocalSocket::readyRead, c, [this, c] {
                QDataStream in(c->readAll());
                QStringList files;
                qint32 line = 0;
                bool wait = false;
                in >> files >> line;
                if (in.status() != QDataStream::Ok || files.size() > 1000)
                    return;
                in >> wait;
                c->write("k");
                c->flush();
                if (wait && in.status() == QDataStream::Ok && !files.isEmpty()) {
                    m_waiting.insert(c, QSet<QString>(files.begin(), files.end()));
                    connect(c, &QLocalSocket::disconnected, this, [this, c] { m_waiting.remove(c); });
                }
                emit openRequested(files, line);
            });
        }
    });
}

void InstanceServer::fileClosed(const QString &path)
{
    for (auto it = m_waiting.begin(); it != m_waiting.end();) {
        it->remove(path);
        if (!it->isEmpty()) {
            ++it;
            continue;
        }
        QLocalSocket *c = it.key();
        it = m_waiting.erase(it);
        c->write("d");
        c->flush();
        c->disconnectFromServer();
    }
}

bool InstanceServer::listen()
{
    const QString path = socketPath();
    if (m_server.listen(path))
        return true;
    // A socket left behind by a window that crashed: nobody answers on it.
    QLocalSocket probe;
    probe.connectToServer(path);
    if (probe.waitForConnected(300))
        return false;
    QLocalServer::removeServer(path);
    return m_server.listen(path);
}

} // namespace uqword
