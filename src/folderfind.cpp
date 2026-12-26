#include "folderfind.h"

#include "foldersearch.h"

#include <QCoreApplication>
#include <QPointer>
#include <QThreadPool>

namespace uqword {

FolderFind::FolderFind(QObject *parent) : QObject(parent) {}

FolderFind::~FolderFind()
{
    if (m_stop)
        m_stop->store(true);
}

void FolderFind::search(const QString &folder, const QString &query, bool caseSensitive)
{
    if (m_stop)
        m_stop->store(true); // the one still running gives up; its answer is dropped
    const int run = ++m_run;
    m_results.clear();
    m_files = 0;
    m_more = false;
    m_busy = !query.isEmpty();
    emit changed();
    if (query.isEmpty())
        return;
    auto stop = std::make_shared<std::atomic<bool>>(false);
    m_stop = stop;
    QPointer<FolderFind> self(this);
    QThreadPool::globalInstance()->start([self, stop, run, folder, query, caseSensitive] {
        const FolderSearchResult found = searchFolder(folder, query, caseSensitive, 1000, stop.get());
        QVariantList rows;
        QString last;
        for (const FolderMatch &m : found.matches) {
            rows.append(QVariantMap{{QStringLiteral("path"), m.path}, {QStringLiteral("name"), m.name},
                                    {QStringLiteral("line"), m.line}, {QStringLiteral("column"), m.column},
                                    {QStringLiteral("text"), m.text.trimmed()},
                                    {QStringLiteral("first"), m.path != last}});
            last = m.path;
        }
        QMetaObject::invokeMethod(qApp, [self, run, rows, found] {
            if (!self || self->m_run != run)
                return;
            self->m_results = rows;
            self->m_files = found.files;
            self->m_more = found.more;
            self->m_busy = false;
            emit self->changed();
        }, Qt::QueuedConnection);
    });
}

} // namespace uqword
