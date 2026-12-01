#include "instance.h"

#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QLocalSocket>
#include <unistd.h>

namespace uqword {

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

bool forwardToRunning(const QStringList &files, int line)
{
    QLocalSocket s;
    s.connectToServer(socketPath());
    if (!s.waitForConnected(500))
        return false;
    QByteArray data;
    QDataStream out(&data, QIODevice::WriteOnly);
    out << files << qint32(line);
    s.write(data);
    if (!s.waitForBytesWritten(1000))
        return false;
    // The window answers one byte once it has the files.
    return s.waitForReadyRead(3000) && s.read(1) == "k";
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
                in >> files >> line;
                if (in.status() != QDataStream::Ok || files.size() > 1000)
                    return;
                c->write("k");
                c->flush();
                emit openRequested(files, line);
            });
        }
    });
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
