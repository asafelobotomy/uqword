// Core tests: settings, find and replace, notes, the session, the default app and the code
// colours. No window.
#include "config.h"
#include "defaultapp.h"
#include "mimetypes.h"
#include "notes.h"
#include "session.h"
#include "syntaxtheme.h"
#include "textops.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace uqword;

static void write(const QString &path, const QByteArray &data)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

class TstCore : public QObject {
    Q_OBJECT
private slots:
    void config()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("c/config.json");
        Config c(path);
        QCOMPARE(c.text("tab_width"), QString("4"));
        QCOMPARE(c.text("word_wrap"), QString("auto"));
        QCOMPARE(c.boolean("line_numbers"), true);
        QCOMPARE(c.text("notes"), QString("~/Documents/Notes"));
        QVERIFY(c.set("tab_width", "8").isEmpty());
        QVERIFY(!c.set("tab_width", "3").isEmpty());
        QVERIFY(c.set("font_size", "14").isEmpty());
        QVERIFY(!c.set("font_size", "99").isEmpty());
        QVERIFY(c.set("font_size", "").isEmpty());
        QVERIFY(!c.set("font_family", "Mono; rm").isEmpty());
        QVERIFY(c.set("line_numbers", "off").isEmpty());
        QVERIFY(!c.set("notes", "relative").isEmpty());
        QVERIFY(!c.set("nope", "1").isEmpty());
        Config again(path);
        QCOMPARE(again.text("tab_width"), QString("8"));
        QCOMPARE(again.boolean("line_numbers"), false);
        QVERIFY(again.reset("tab_width").isEmpty());
        QCOMPARE(Config(path).text("tab_width"), QString("4"));
    }

    void find()
    {
        const QString t = "Foo foo food\nfoo";
        FindOptions o;
        QCOMPARE(findAll(t, "foo", o).size(), 4);
        o.caseSensitive = true;
        QCOMPARE(findAll(t, "foo", o).size(), 3);
        o.wholeWord = true;
        QCOMPARE(findAll(t, "foo", o).size(), 2);
        FindOptions re;
        re.regex = true;
        QCOMPARE(findAll(t, "^foo$", re).size(), 1);
        QCOMPARE(findAll(t, "", re).size(), 0);
        QString err;
        QVERIFY(!patternFor("(", re, &err).isValid());
        QVERIFY(!err.isEmpty());
        QCOMPARE(findAll(t, "(", re).size(), 0);
        // Plain text is never a pattern.
        QCOMPARE(findAll("a.b axb", "a.b", FindOptions()).size(), 1);
        QCOMPARE(findNext(t, "foo", FindOptions(), 5, false).start, 8);
        QCOMPARE(findNext(t, "foo", FindOptions(), 14, false).start, 0); // wraps
        QCOMPARE(findNext(t, "foo", FindOptions(), 4, true).start, 0);
        QCOMPARE(findNext(t, "foo", FindOptions(), 0, true).start, 13); // wraps back
        QCOMPARE(findNext(t, "zzz", FindOptions(), 0, false).start, -1);
    }

    void replace()
    {
        int n = 0;
        QCOMPARE(replaceAll("a1 b2 c3", "([a-z])(\\d)", "\\2\\1", {false, false, true}, &n), QString("1a 2b 3c"));
        QCOMPARE(n, 3);
        QCOMPARE(replaceAll("x.y", ".", "$1", FindOptions(), &n), QString("x$1y"));
        QCOMPARE(n, 1);
        QCOMPARE(replaceAll("a,b", ",", "\\n", {false, false, true}, &n), QString("a\nb"));
        QCOMPARE(replaceAll("aaa", "a", "aa", FindOptions(), &n), QString("aaaaaa"));
        QCOMPARE(n, 3);
        QCOMPARE(replaceAll("abc", "", "x", FindOptions(), &n), QString("abc"));
        QCOMPARE(n, 0);
    }

    void notes()
    {
        QTemporaryDir dir;
        write(dir.filePath("a.md"), "# Shopping\n\nmilk and eggs\n");
        QTest::qWait(20);
        write(dir.filePath("b.txt"), "\n\nplain first line\nsecond");
        write(dir.filePath("c.png"), "x");
        const QJsonArray all = listNotes(dir.path());
        QCOMPARE(all.size(), 2);
        QCOMPARE(all.at(0).toObject().value("title").toString(), QString("plain first line"));
        QCOMPARE(all.at(1).toObject().value("title").toString(), QString("Shopping"));
        QCOMPARE(all.at(1).toObject().value("snippet").toString(), QString("milk and eggs"));
        QCOMPARE(searchNotes(dir.path(), "EGGS milk").size(), 1);
        QCOMPARE(searchNotes(dir.path(), "nothing").size(), 0);
        QCOMPARE(titleOf("---\n## Two\n"), QString("Two"));
        QCOMPARE(titleOf("   \n"), QString());
        QCOMPARE(newNotePath(dir.path(), "a/b: c"), dir.filePath("a b: c.md"));
        write(dir.filePath("Note.md"), "x");
        QCOMPARE(newNotePath(dir.path(), "  "), dir.filePath("Note 2.md"));
        QCOMPARE(newNotePath(dir.path(), "..hidden"), dir.filePath("hidden.md"));
        QCOMPARE(expandHome("~/x"), QDir::homePath() + "/x");
    }

    void session()
    {
        QTemporaryDir dir;
        Session s(dir.path());
        QVERIFY(s.load().value("docs").toArray().isEmpty());
        write(dir.filePath("f.txt"), "x");
        const QJsonArray docs{QJsonObject{{"path", dir.filePath("f.txt")}, {"cursor", 3}},
                              QJsonObject{{"text", "draft text"}, {"title", "Untitled"}}};
        QVERIFY(s.save(docs, 1).isEmpty());
        const QJsonObject back = s.load();
        QCOMPARE(back.value("current").toInt(), 1);
        const QJsonArray d = back.value("docs").toArray();
        QCOMPARE(d.size(), 2);
        QCOMPARE(d.at(0).toObject().value("cursor").toInt(), 3);
        QCOMPARE(d.at(1).toObject().value("text").toString(), QString("draft text"));
        const QString draft = d.at(1).toObject().value("draft").toString();
        QVERIFY(QFile::exists(dir.filePath("drafts/" + draft + ".txt")));
        // A draft no longer listed is deleted.
        QVERIFY(s.save(QJsonArray{docs.at(0)}, 0).isEmpty());
        QVERIFY(!QFile::exists(dir.filePath("drafts/" + draft + ".txt")));
        // A draft name can't point outside the drafts folder.
        write(dir.filePath("session.json"), R"({"docs":[{"draft":"../../etc/passwd"}]})");
        QVERIFY(s.load().value("docs").toArray().isEmpty());
        s.addRecent(dir.filePath("f.txt"));
        s.addRecent(dir.filePath("gone.txt"));
        QCOMPARE(s.recent(), QStringList{dir.filePath("f.txt")});
        s.clearRecent();
        QVERIFY(s.recent().isEmpty());
    }

    void extraWindowsKeepTheirOwnDrafts()
    {
        QTemporaryDir dir;
        Session first(dir.path());
        const QJsonArray mine{QJsonObject{{"text", "first window"}, {"title", "A"}}};
        QVERIFY(first.save(mine, 0).isEmpty());
        QString orphan;
        {
            Session extra = Session::forExtraWindow(dir.path());
            QVERIFY(extra.extra());
            QVERIFY(extra.dir().startsWith(dir.path() + "/windows/"));
            QVERIFY(extra.load().value("docs").toArray().isEmpty()); // it doesn't open the first one's
            QVERIFY(extra.save(QJsonArray{QJsonObject{{"text", "second window"}, {"title", "B"}}}, 0).isEmpty());
            // Each save left the other's draft alone.
            QVERIFY(first.save(first.load().value("docs").toArray(), 0).isEmpty());
            QCOMPARE(first.load().value("docs").toArray().size(), 1);
            QCOMPARE(extra.load().value("docs").toArray().at(0).toObject().value("text").toString(), QString("second window"));
            // While that window runs, its work is not taken from it.
            QCOMPARE(first.adopt(), 0);
            // Recent files are shared.
            write(dir.filePath("r.txt"), "x");
            extra.addRecent(dir.filePath("r.txt"));
            QCOMPARE(first.recent(), QStringList{dir.filePath("r.txt")});
            orphan = extra.dir();
        }
        // It ended with unsaved text kept: the folder stays for the next first window.
        QVERIFY(QFileInfo::exists(orphan + "/session.json"));
        QCOMPARE(first.adopt(), 1);
        QVERIFY(!QFileInfo::exists(orphan));
        const QJsonArray all = first.load().value("docs").toArray();
        QCOMPARE(all.size(), 2);
        QCOMPARE(all.at(1).toObject().value("text").toString(), QString("second window"));
        // An extra window that ends with nothing unsaved leaves nothing behind.
        QString gone;
        {
            Session extra = Session::forExtraWindow(dir.path());
            QVERIFY(extra.save(QJsonArray{QJsonObject{{"path", dir.filePath("r.txt")}}}, 0).isEmpty());
            gone = extra.dir();
        }
        QVERIFY(!QFileInfo::exists(gone));
    }

    void syntaxColours()
    {
        const Palette p = paletteFrom({{"present", true}, {"variant", "light"},
                                       {"colors", QVariantMap{{"text", "#101010"}, {"accent", "#3366ff"}}}});
        QVERIFY(!p.dark);
        QCOMPARE(p.text, QColor("#101010"));
        QCOMPARE(p.bg, QColor("#1f1f22")); // missing colours fall back
        const QJsonObject t = syntaxTheme(p);
        QCOMPARE(t.value("metadata").toObject().value("name").toString(), QString("uQ"));
        const QJsonObject styles = t.value("text-styles").toObject();
        QCOMPARE(styles.value("Keyword").toObject().value("text-color").toString(), QString("#3366ff"));
        QCOMPARE(styles.value("Normal").toObject().value("text-color").toString(), QString("#101010"));
        QVERIFY(styles.value("Comment").toObject().value("italic").toBool());
        QVERIFY(paletteFrom({}).dark);
        QTemporaryDir dir;
        QVERIFY(writeSyntaxTheme(dir.path(), p));
        QVERIFY(!writeSyntaxTheme(dir.path(), p)); // unchanged: not written again
        QVERIFY(QFile::exists(dir.filePath("themes/uq.theme")));
    }

    void defaults()
    {
        QTemporaryDir dir;
        const QString user = dir.filePath("mimeapps.list");
        write(user, "[Default Applications]\ntext/plain=org.kde.kwrite.desktop;\nimage/png=uqview.desktop;\n");
        QCOMPARE(defaultStatus(user, {}).value("text").toString(), QString("org.kde.kwrite.desktop"));
        QVERIFY(makeDefault(user).isEmpty());
        const QJsonObject s = defaultStatus(user, {});
        QVERIFY(s.value("default").toBool());
        QCOMPARE(s.value("ours").toInt(), int(mimeTypes().size()));
        QCOMPARE(defaultFor("image/png", user, {}), QString("uqview.desktop"));
    }
};

QTEST_GUILESS_MAIN(TstCore)
#include "tst_core.moc"
