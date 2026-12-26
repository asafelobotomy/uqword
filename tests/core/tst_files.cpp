// Reading and saving files: encodings and line endings survive a round trip, binaries are
// refused, saving is all-or-nothing and keeps permissions and symlinks.
#include "fileio.h"

#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>
#include <unistd.h>

using namespace uqword;

static QByteArray readAll(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

class TstFiles : public QObject {
    Q_OBJECT
private slots:
    void lineEndings()
    {
        Loaded l = decodeText("a\r\nb\r\nc");
        QCOMPARE(l.eol, QString("CRLF"));
        QCOMPARE(l.text, QString("a\nb\nc"));
        QCOMPARE(decodeText("a\nb").eol, QString("LF"));
        QCOMPARE(decodeText("a\rb\rc").eol, QString("CR"));
        QCOMPARE(decodeText("a\rb\rc").text, QString("a\nb\nc"));
        QCOMPARE(decodeText("").eol, QString("LF"));
    }

    void encodings()
    {
        QCOMPARE(decodeText("caf\xc3\xa9").encoding, QString("UTF-8"));
        QCOMPARE(decodeText("caf\xc3\xa9").text, QString::fromUtf8("café"));
        const Loaded bom = decodeText("\xEF\xBB\xBFhi");
        QCOMPARE(bom.encoding, QString("UTF-8 BOM"));
        QCOMPARE(bom.text, QString("hi"));
        const Loaded latin = decodeText("caf\xe9");
        QCOMPARE(latin.encoding, QString("ISO-8859-1"));
        QCOMPARE(latin.text, QString::fromUtf8("café"));
        const Loaded u16 = decodeText(QByteArray("\xFF\xFEh\0i\0", 6));
        QCOMPARE(u16.encoding, QString("UTF-16LE"));
        QCOMPARE(u16.text, QString("hi"));
    }

    void binaryIsRefusedUnlessForced()
    {
        const QByteArray bin("ELF\0\0\x01\x02", 7);
        QVERIFY(decodeText(bin).binary);
        QVERIFY(decodeText(bin).text.isEmpty());
        QVERIFY(!decodeText(bin, true).binary);
    }

    void prepare()
    {
        SaveOptions o;
        QCOMPARE(prepareText("a  \nb", o), QString("a  \nb\n"));
        o.trimTrailing = true;
        o.eol = "CRLF";
        QCOMPARE(prepareText("a  \nb\t", o), QString("a\r\nb\r\n"));
        o.finalNewline = false;
        QCOMPARE(prepareText("x", o), QString("x"));
        QCOMPARE(prepareText("", SaveOptions()), QString(""));
    }

    void roundTrip()
    {
        QTemporaryDir dir;
        const QString p = dir.filePath("sub/win.txt");
        SaveOptions o;
        o.eol = "CRLF";
        o.encoding = "UTF-8 BOM";
        QVERIFY(writeText(p, "one\ntwo", o).isEmpty());
        QCOMPARE(readAll(p), QByteArray("\xEF\xBB\xBFone\r\ntwo\r\n"));
        const Loaded l = readText(p);
        QCOMPARE(l.text, QString("one\ntwo\n"));
        QCOMPARE(l.eol, QString("CRLF"));
        QCOMPARE(l.encoding, QString("UTF-8 BOM"));
        // Latin-1 that can't hold a character is written as UTF-8 rather than lose it.
        QCOMPARE(encodeText(QString::fromUtf8("€"), "ISO-8859-1"), QString::fromUtf8("€").toUtf8());
        QCOMPARE(encodeText(QString::fromUtf8("é"), "ISO-8859-1"), QByteArray("\xe9"));
    }

    void keepsPermissionsAndSymlinks()
    {
        QTemporaryDir dir;
        const QString real = dir.filePath("script.sh");
        QVERIFY(writeText(real, "#!/bin/sh\n", SaveOptions()).isEmpty());
        QFile::setPermissions(real, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        const QString link = dir.filePath("link.sh");
        QVERIFY(QFile::link(real, link));
        QVERIFY(writeText(link, "#!/bin/sh\necho hi\n", SaveOptions()).isEmpty());
        QVERIFY(QFileInfo(link).isSymLink());
        QCOMPARE(readAll(real), QByteArray("#!/bin/sh\necho hi\n"));
        QVERIFY(QFileInfo(real).permissions() & QFile::ExeOwner);
    }

    void savesAFileInAFolderThatCantBeWritten()
    {
        // root may write anywhere, so there the folder's mode proves nothing.
        if (::geteuid() == 0)
            QSKIP("needs an ordinary user");
        QTemporaryDir dir;
        const QString folder = dir.filePath("locked");
        QVERIFY(QDir().mkpath(folder));
        const QString path = folder + "/notes.txt";
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("old\n");
        }
        QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner));
        const QString e = writeText(path, QStringLiteral("new\n"), SaveOptions{});
        QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QCOMPARE(e, QString());
        QCOMPARE(readText(path).text, QStringLiteral("new\n"));
    }
    void missingAndFolders()
    {
        QTemporaryDir dir;
        const Loaded none = readText(dir.filePath("new.txt"));
        QVERIFY(none.error.isEmpty());
        QVERIFY(none.text.isEmpty());
        QVERIFY(!readText(dir.path()).error.isEmpty());
        QVERIFY(!writeText("/proc/uqword-cannot/x", "x", SaveOptions()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TstFiles)
#include "tst_files.moc"
