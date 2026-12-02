// What uQword remembers between runs, in $XDG_STATE_HOME/uqword: the open documents (files by
// path, unsaved new documents as drafts) and the recently opened files.
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace uqword {

/// $UQWORD_STATE, else $XDG_STATE_HOME/uqword, else ~/.local/state/uqword.
QString stateDir();

class Session {
public:
    explicit Session(QString dir = stateDir());

    /// `{docs: [{path?, draft?, title?, cursor, language?}], current}`; drafts come back with
    /// their text in `text`. Empty when nothing was saved.
    QJsonObject load() const;
    /// Writes the session. Each doc with `text` and no `path` is kept as a draft file; drafts
    /// no longer listed are deleted. Returns an error message or an empty string.
    QString save(const QJsonArray &docs, int current) const;

    /// The newest first, at most 15, only files that still exist.
    QStringList recent() const;
    void addRecent(const QString &path) const;
    void clearRecent() const;

    QString dir() const { return m_dir; }

private:
    QString m_dir;
};

} // namespace uqword
