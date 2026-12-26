// Find in folder and links between notes: which lines a folder search finds and what it passes
// over, and where a [[link]] leads.
#include "foldersearch.h"
#include "notes.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace uqword;

class TstFinding : public QObject {
    Q_OBJECT
    QTemporaryDir m_dir;

    void write(const QString &name, const QByteArray &text)
    {
        const QString path = m_dir.filePath(name);
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        write("a.txt", "first line\nthe Needle is here\nlast\n");
        write("sub/deep/b.md", "# Title\n\nno match\nneedle twice needle\r\n");
        write(".hidden/c.txt", "needle in a hidden folder\n");
        write(".secret.txt", "needle in a hidden file\n");
        write("node_modules/d.js", "needle in a package\n");
        write("blob.bin", QByteArray("needle\0binary", 13));
        write("big.txt", QByteArray(3 * 1024 * 1024, 'x') + "\nneedle\n");
        write("wide.txt", QByteArray(500, 'a') + " needle " + QByteArray(500, 'b') + "\n");
        QVERIFY(QFile::link(m_dir.path(), m_dir.filePath("loop")));
    }
    void findsLinesInTextFiles()
    {
        const FolderSearchResult r = searchFolder(m_dir.path(), "needle", false);
        QStringList found;
        for (const FolderMatch &m : r.matches)
            found << QStringLiteral("%1:%2:%3").arg(m.name).arg(m.line).arg(m.column);
        QCOMPARE(found, QStringList({"a.txt:2:4", "wide.txt:1:501", "sub/deep/b.md:4:0"}));
        QCOMPARE(r.matches.at(0).text, QString("the Needle is here"));
        QCOMPARE(r.matches.at(2).text, QString("needle twice needle")); // one row a line, no \r
        QVERIFY(!r.more);
        QCOMPARE(r.files, 3);
    }
    void aLongLineIsCutRoundThePlace()
    {
        const FolderSearchResult r = searchFolder(m_dir.path(), "needle", false);
        const QString text = r.matches.at(1).text;
        QVERIFY(text.size() < 260);
        QVERIFY(text.contains("needle"));
        QVERIFY(text.startsWith(u'…') && text.endsWith(u'…'));
    }
    void capitalsOnlyWhenAsked()
    {
        QCOMPARE(searchFolder(m_dir.path(), "needle", true).matches.size(), 2);
        QCOMPARE(searchFolder(m_dir.path(), "NEEDLE", true).matches.size(), 0);
        QCOMPARE(searchFolder(m_dir.path(), "", false).matches.size(), 0);
        QCOMPARE(searchFolder(m_dir.filePath("nowhere"), "needle", false).matches.size(), 0);
    }
    void stopsAtTheLimitAndWhenTold()
    {
        const FolderSearchResult r = searchFolder(m_dir.path(), "needle", false, 2);
        QCOMPARE(r.matches.size(), 2);
        QVERIFY(r.more);
        std::atomic<bool> stop{true};
        QCOMPARE(searchFolder(m_dir.path(), "needle", false, 1000, &stop).matches.size(), 0);
    }

    void linkUnderTheCursor()
    {
        const QString line = "See [[Shopping list]] and [[Trip|our trip]] or [[Plan#Costs]].";
        QCOMPARE(noteLinkAt(line, 0), QString());
        QCOMPARE(noteLinkAt(line, 4), QString("Shopping list")); // on the first [
        QCOMPARE(noteLinkAt(line, 10), QString("Shopping list"));
        QCOMPARE(noteLinkAt(line, 21), QString("Shopping list")); // just after ]]
        QCOMPARE(noteLinkAt(line, 23), QString());                // in " and "
        QCOMPARE(noteLinkAt(line, 30), QString("Trip"));
        QCOMPARE(noteLinkAt(line, 52), QString("Plan"));
        QCOMPARE(noteLinkAt("[[open only", 5), QString());
        QCOMPARE(noteLinkAt("[[]] x", 2), QString());
    }
    void whereALinkLeads()
    {
        write("notes/Shopping list.md", "# Groceries\n");
        write("notes/2026-plan.md", "# Plan for the year\n\ntext\n");
        write("other/Shopping list.txt", "other\n");
        const QString notes = m_dir.filePath("notes"), other = m_dir.filePath("other");
        QCOMPARE(findNote({notes, other}, "shopping LIST"), notes + "/Shopping list.md"); // by file name
        QCOMPARE(findNote({other, notes}, "Shopping list"), other + "/Shopping list.txt"); // nearest folder first
        QCOMPARE(findNote({notes}, "Plan for the year"), notes + "/2026-plan.md");         // by its heading
        QCOMPARE(findNote({notes, other}, "Nothing"), QString());
        QCOMPARE(findNote({notes}, " "), QString());
    }
    void aMissingNoteIsMade()
    {
        const QString folder = m_dir.filePath("made/here");
        const QString path = createNoteIn(folder, "New idea");
        QCOMPARE(path, folder + "/New idea.md");
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("# New idea\n\n"));
        QCOMPARE(findNote({folder}, "new idea"), path);
        QCOMPARE(createNoteIn(folder, "a/b"), folder + "/a b.md"); // never outside the folder
        QCOMPARE(createNoteIn(folder, "  "), QString());
    }
};

QTEST_GUILESS_MAIN(TstFinding)
#include "tst_finding.moc"
