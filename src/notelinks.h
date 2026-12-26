// Links between notes: `[[Shopping list]]` in a Markdown note leads to the note of that name
// beside it (or in the notes folder), which is made when it doesn't exist yet. QML: `NoteLinks`.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace uqword {

class NoteLinks : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;
    /// The note the link at `column` of `line` names, or "".
    Q_INVOKABLE QString at(const QString &line, int column) const;
    /// The file of the note called `title`, seen from the document at `fromPath` ("" for one not
    /// saved yet): beside it first, then in the notes folder. "" when there is none.
    Q_INVOKABLE QString find(const QString &fromPath, const QString &title) const;
    /// Makes that note: beside `fromPath`, or in the notes folder for a document not saved yet.
    Q_INVOKABLE QString create(const QString &fromPath, const QString &title) const;
};

} // namespace uqword
