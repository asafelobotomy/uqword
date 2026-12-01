// One uQword window per session: opening a file while uQword runs opens it in that window as a
// new tab. The running window listens on a local socket in $XDG_RUNTIME_DIR.
#pragma once

#include <QLocalServer>
#include <QObject>
#include <QStringList>

namespace uqword {

/// $XDG_RUNTIME_DIR/uqword.sock (or a per-user name in /tmp without one).
QString socketPath();

/// Hands `files` (absolute paths) and `line` to the running window. False when none answers.
bool forwardToRunning(const QStringList &files, int line);

class InstanceServer : public QObject {
    Q_OBJECT
public:
    explicit InstanceServer(QObject *parent = nullptr);
    /// Starts listening; false when another window already does (or the socket can't be made).
    bool listen();

signals:
    void openRequested(const QStringList &files, int line);

private:
    QLocalServer m_server;
};

} // namespace uqword
