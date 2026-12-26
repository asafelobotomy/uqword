// Find in folder: the lines of the text files below a folder that hold some words. Hidden files
// and folders, files that aren't text and big ones are passed over, and links to folders are
// not followed, so a search can't wander off or hang on a huge tree.
#pragma once

#include <QList>
#include <QString>

#include <atomic>

namespace uqword {

struct FolderMatch {
    QString path;   // the file
    QString name;   // its path below the folder searched
    int line;       // 1-based
    int column;     // 0-based, where the words start in the line
    QString text;   // the line, cut to about 200 characters round the place
};

struct FolderSearchResult {
    QList<FolderMatch> matches;
    int files = 0;       // files read
    bool more = false;   // stopped at the limit: there are more
};

/// One match per line. `stop` set from another thread ends the search early.
FolderSearchResult searchFolder(const QString &folder, const QString &query, bool caseSensitive,
                                int limit = 1000, const std::atomic<bool> *stop = nullptr);

} // namespace uqword
