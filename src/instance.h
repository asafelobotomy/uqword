// One uQword window per session: opening a file while uQword runs opens it in that window as a
// new tab. The running window listens on a local socket in $XDG_RUNTIME_DIR.
#pragma once

#include <QHash>
#include <QLocalServer>
#include <QSet>
#include <QObject>
#include <QStringList>

namespace uqword {

/// $XDG_RUNTIME_DIR/uqword.sock (or a per-user name in /tmp without one).
QString socketPath();

/// Hands `files` (absolute paths) and `line` to the running window. False when none answers.
/// With `wait`, returns only once the window has closed them all (or quit): `uqword --wait` as
/// git's or a terminal's editor.
bool forwardToRunning(const QStringList &files, int line, bool wait = false);

class InstanceServer : public QObject {
    Q_OBJECT
public:
    explicit InstanceServer(QObject *parent = nullptr);
    /// Starts listening; false when another window already does (or the socket can't be made).
    bool listen();

    /// A tab for `path` closed: answers the `--wait` callers that were waiting only on it.
    void fileClosed(const QString &path);

signals:
    void openRequested(const QStringList &files, int line);

private:
    QLocalServer m_server;
    QHash<QLocalSocket *, QSet<QString>> m_waiting;
};

} // namespace uqword
