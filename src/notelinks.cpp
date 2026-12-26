#include "notelinks.h"

#include "config.h"
#include "notes.h"

#include <QFileInfo>

namespace uqword {

namespace {
QString notesFolder() { return Config().text(QStringLiteral("notes")); }
QString beside(const QString &fromPath) { return fromPath.isEmpty() ? QString() : QFileInfo(fromPath).absolutePath(); }
} // namespace

QString NoteLinks::at(const QString &line, int column) const { return noteLinkAt(line, column); }

QString NoteLinks::find(const QString &fromPath, const QString &title) const
{
    QStringList folders;
    if (!beside(fromPath).isEmpty())
        folders << beside(fromPath);
    folders << notesFolder();
    return findNote(folders, title);
}

QString NoteLinks::create(const QString &fromPath, const QString &title) const
{
    return createNoteIn(beside(fromPath).isEmpty() ? notesFolder() : beside(fromPath), title);
}

} // namespace uqword
