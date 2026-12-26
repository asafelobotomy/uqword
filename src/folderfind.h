// The Find in folder panel's search: runs off the window's thread, so a big folder never holds
// up typing, and a newer search takes the place of one still running. QML: `FolderFind`.
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <atomic>
#include <memory>

namespace uqword {

class FolderFind : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    /// `[{path, name, line, column, text, first}]`: `first` on a file's first row.
    Q_PROPERTY(QVariantList results READ results NOTIFY changed)
    Q_PROPERTY(int files READ files NOTIFY changed)
    /// True when the search stopped at 1000 places.
    Q_PROPERTY(bool more READ more NOTIFY changed)

public:
    explicit FolderFind(QObject *parent = nullptr);
    ~FolderFind() override;
    bool busy() const { return m_busy; }
    QVariantList results() const { return m_results; }
    int files() const { return m_files; }
    bool more() const { return m_more; }

    /// Starts a search ("" clears); `changed` when it is done.
    Q_INVOKABLE void search(const QString &folder, const QString &query, bool caseSensitive);

signals:
    void changed();

private:
    std::shared_ptr<std::atomic<bool>> m_stop;
    QVariantList m_results;
    int m_files = 0, m_run = 0;
    bool m_busy = false, m_more = false;
};

} // namespace uqword
