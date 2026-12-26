// What uQword remembers between runs, in $XDG_STATE_HOME/uqword: the open documents (files by
// path, unsaved new documents as drafts) and the recently opened files.
//
// The first window owns that folder. Any further window (`--new-window`, or one started while
// the first was too busy to answer) keeps its documents in a folder of its own under windows/,
// held by a lock file while it runs, so two windows never delete each other's drafts. When such
// a window ends normally with nothing unsaved its folder goes; when it crashed, the folder
// stays, its lock goes stale, and the next first window takes its unsaved work in (adopt()).
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QLockFile>
#include <QString>
#include <QStringList>
#include <memory>

namespace uqword {

/// $UQWORD_STATE, else $XDG_STATE_HOME/uqword, else ~/.local/state/uqword.
QString stateDir();

class Session {
public:
    explicit Session(QString dir = stateDir());
    /// The store of a window that isn't the first: a new folder under `base`/windows, locked
    /// until this object goes. Recent files stay in `base`, shared by every window.
    static Session forExtraWindow(const QString &base = stateDir());
    Session(Session &&) = default;
    ~Session();

    /// `{docs: [{path?, draft?, title?, cursor, language?}], current}`; drafts come back with
    /// their text in `text`. Empty when nothing was saved.
    QJsonObject load() const;
    /// Writes the session. Each doc with `text` and no `path` is kept as a draft file; drafts
    /// no longer listed are deleted. Returns an error message or an empty string.
    QString save(const QJsonArray &docs, int current) const;
    /// The first window only: moves the unsaved documents of extra windows that crashed (their
    /// lock is stale) into this session and removes their folders. How many documents came in.
    int adopt() const;

    /// The newest first, at most 15, only files that still exist.
    QStringList recent() const;
    void addRecent(const QString &path) const;
    void clearRecent() const;

    QString dir() const { return m_dir; }
    bool extra() const { return m_lock != nullptr; }

private:
    QString m_dir;
    QString m_base;                    // where recent.json is: m_dir, or the first window's folder
    std::unique_ptr<QLockFile> m_lock; // an extra window's hold on its folder
};

} // namespace uqword
