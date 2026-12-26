// Spell check: which words of a line are checked, and the dictionary's answers. The dictionary is
// a tiny one made here (DICPATH), so the test needs none installed.
#include "spell.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace uqword;

namespace {
QStringList words(const QString &line, bool markdown)
{
    QStringList out;
    for (const WordSpan &w : wordsIn(line, markdown))
        out << line.mid(w.start, w.length);
    return out;
}
void write(const QString &path, const QByteArray &text)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(text);
}
} // namespace

class TstSpell : public QObject {
    Q_OBJECT
    QTemporaryDir m_dir;

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        write(m_dir.filePath("xx_XX.aff"), "SET UTF-8\nTRY esianrtolcdugmphbyfvkwz\n");
        write(m_dir.filePath("xx_XX.dic"), "6\nreceived\nletter\ncolour\nfence\ncafé\ndon't\n");
        qputenv("DICPATH", m_dir.path().toUtf8());
        qputenv("XDG_CONFIG_HOME", m_dir.filePath("config").toUtf8());
    }
    void wordsOfALine()
    {
        QCOMPARE(words("I recieved your letter.", false), QStringList({"recieved", "your", "letter"})); // one letter is no word to check
        QCOMPARE(words("don't stop — the café’s open", false), QStringList({"don't", "stop", "the", "café’s", "open"}));
        // Not words to check: digits, inner capitals, all capitals, addresses and paths.
        QCOMPARE(words("iPhone 4s costs NASA x86 dollars", false), QStringList({"costs", "dollars"}));
        QCOMPARE(words("see https://example.org/page or ann@example.org or ~/notes/todo.txt now", false),
                 QStringList({"see", "or", "or", "now"}));
        QCOMPARE(words("'quoted' words", false), QStringList({"quoted", "words"}));
    }
    void markdownLeavesCodeAndLinksAlone()
    {
        QCOMPARE(words("run `teh code` and see [[Fense notes]] here", true), QStringList({"run", "and", "see", "here"}));
        QCOMPARE(words("run `teh code` here", false), QStringList({"run", "teh", "code", "here"}));
        QCOMPARE(words("a [good link](http://example.org/naybour) ends", true), QStringList({"good", "link", "ends"}));
    }
    void spans()
    {
        const QList<WordSpan> w = wordsIn("  the fence", false);
        QCOMPARE(w.size(), 2);
        QCOMPARE(w[1].start, 6);
        QCOMPARE(w[1].length, 5);
    }
    void dictionaryAnswers()
    {
        Speller &s = Speller::get("xx_XX");
        QVERIFY(s.available());
        QCOMPARE(s.language(), QString("xx_XX"));
        QVERIFY(s.knows("received"));
        QVERIFY(s.knows("Received")); // a capital at the start of a sentence
        QVERIFY(s.knows("café"));
        QVERIFY(s.knows("don’t")); // a curly apostrophe is the same word
        QVERIFY(!s.knows("recieved"));
        QVERIFY(s.suggest("recieved").contains("received"));
        QVERIFY(Speller::installed().contains("xx_XX"));
    }
    void learntWordsStay()
    {
        Speller &s = Speller::get("xx_XX");
        QVERIFY(!s.knows("naybour"));
        const int before = s.revision();
        s.learn("naybour");
        QVERIFY(s.knows("naybour"));
        QVERIFY(s.revision() > before);
        QFile f(m_dir.filePath("config/uqword/words.txt"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("naybour\n"));
    }
    void noDictionaryMarksNothing()
    {
        Speller &s = Speller::get("zz_ZZ");
        QVERIFY(!s.available());
        QVERIFY(s.knows("anything")); // nothing is called wrong without a dictionary
    }
};

QTEST_GUILESS_MAIN(TstSpell)
#include "tst_spell.moc"
