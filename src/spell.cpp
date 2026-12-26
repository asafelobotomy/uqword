#include "spell.h"

#include "config.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringDecoder>
#include <QStringEncoder>

#include <hunspell/hunspell.hxx>

#include <map>

namespace uqword {

namespace {
QStringList dictDirs()
{
    QStringList dirs{QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/hunspell")};
    const QString extra = qEnvironmentVariable("DICPATH");
    if (!extra.isEmpty())
        dirs = extra.split(u':', Qt::SkipEmptyParts) + dirs;
    return dirs + QStringList{QStringLiteral("/usr/share/hunspell"), QStringLiteral("/usr/share/myspell/dicts"),
                              QStringLiteral("/usr/share/myspell")};
}

// The .dic file for a language name: that name, else another country of the same language
// (en_NZ takes en_GB or en_US), in the order of the folders.
QString findDict(const QString &want)
{
    const QString lang = want.section(u'_', 0, 0);
    QString sameLanguage;
    for (const QString &d : dictDirs()) {
        if (QFileInfo::exists(d + u'/' + want + QStringLiteral(".dic")) && QFileInfo::exists(d + u'/' + want + QStringLiteral(".aff")))
            return d + u'/' + want;
        if (!sameLanguage.isEmpty())
            continue;
        const QStringList all = QDir(d).entryList({lang + QStringLiteral("_*.dic"), lang + QStringLiteral(".dic")}, QDir::Files, QDir::Name);
        for (const QString &f : all) {
            const QString base = d + u'/' + f.chopped(4);
            if (QFileInfo::exists(base + QStringLiteral(".aff"))) {
                sameLanguage = base;
                break;
            }
        }
    }
    return sameLanguage;
}

QString wordsFile() { return QFileInfo(configPath()).absolutePath() + QStringLiteral("/words.txt"); }

bool wordChar(QChar c) { return c.isLetter() || c.isMark(); }
} // namespace

QList<WordSpan> wordsIn(const QString &line, bool markdown)
{
    QList<WordSpan> out;
    const int n = line.size();
    bool code = false;
    for (int i = 0; i < n;) {
        const QChar c = line.at(i);
        if (markdown && c == u'`') {
            code = !code;
            ++i;
            continue;
        }
        if (markdown && !code && line.mid(i, 2) == QLatin1String("[[")) {
            const int end = line.indexOf(QLatin1String("]]"), i);
            if (end > 0) {
                i = end + 2;
                continue;
            }
        }
        if (code || !(wordChar(c) || c.isDigit())) {
            ++i;
            continue;
        }
        // A run of things that stick together: letters, digits and the signs of names and addresses.
        int j = i;
        bool plain = true;
        while (j < n) {
            const QChar d = line.at(j);
            const bool apostrophe = (d == u'\'' || d == u'’') && j + 1 < n && wordChar(line.at(j + 1)) && j > i;
            if (wordChar(d) || apostrophe) {
                // part of the word
            } else if (d.isDigit() || d == u'_' || d == u'@' || d == u'/' || d == u'\\' || d == u':'
                       || ((d == u'.' || d == u'-') && j + 1 < n && (wordChar(line.at(j + 1)) || line.at(j + 1).isDigit()))) {
                plain = plain && d == u'-'; // a hyphen joins two words that are each checked below
            } else {
                break;
            }
            ++j;
        }
        if (plain && j - i > 1) {
            // Hyphenated: each part on its own.
            for (int a = i; a < j;) {
                int b = line.indexOf(u'-', a);
                if (b < 0 || b > j)
                    b = j;
                bool up = true, inner = false;
                for (int k = a; k < b; ++k) {
                    up = up && !line.at(k).isLower();
                    inner = inner || (k > a && line.at(k).isUpper());
                }
                if (b - a > 1 && !up && !inner)
                    out.append({a, b - a});
                a = b + 1;
            }
        }
        i = qMax(j, i + 1);
    }
    return out;
}

Speller &Speller::get(const QString &language)
{
    static std::map<QString, std::unique_ptr<Speller>> all;
    auto &s = all[language];
    if (!s)
        s.reset(new Speller(language));
    return *s;
}

Speller::~Speller() = default;

Speller::Speller(const QString &language)
{
    QString want = language;
    if (want.isEmpty())
        want = QLocale::system().name(); // "en_GB"
    if (want == QLatin1String("C") || want.isEmpty())
        want = QStringLiteral("en_US");
    const QString base = findDict(want);
    if (base.isEmpty())
        return;
    m_dict = std::make_unique<Hunspell>(QFile::encodeName(base + QStringLiteral(".aff")).constData(),
                                        QFile::encodeName(base + QStringLiteral(".dic")).constData());
    m_language = QFileInfo(base).fileName();
    m_encoding = QByteArray(m_dict->get_dict_encoding().c_str());
    QFile own(wordsFile());
    if (own.open(QIODevice::ReadOnly)) {
        const QList<QByteArray> lines = own.readAll().split('\n');
        for (const QByteArray &w : lines) {
            if (!w.trimmed().isEmpty())
                m_dict->add(encode(QString::fromUtf8(w.trimmed())).toStdString());
        }
    }
}

QByteArray Speller::encode(const QString &word) const
{
    QString w = word;
    w.replace(u'’', u'\'');
    QStringEncoder enc(m_encoding.isEmpty() ? "UTF-8" : m_encoding.constData());
    return enc.isValid() ? QByteArray(enc.encode(w)) : w.toUtf8();
}

bool Speller::knows(const QString &word)
{
    if (!m_dict)
        return true;
    const auto it = m_known.constFind(word);
    if (it != m_known.constEnd())
        return *it;
    const bool ok = m_dict->spell(encode(word).toStdString());
    if (m_known.size() > 50000)
        m_known.clear();
    m_known.insert(word, ok);
    return ok;
}

QStringList Speller::suggest(const QString &word)
{
    QStringList out;
    if (!m_dict)
        return out;
    QStringDecoder dec(m_encoding.isEmpty() ? "UTF-8" : m_encoding.constData());
    for (const std::string &s : m_dict->suggest(encode(word).toStdString())) {
        out.append(dec.isValid() ? QString(dec.decode(QByteArrayView(s.data(), qsizetype(s.size())))) : QString::fromStdString(s));
        if (out.size() == 8)
            break;
    }
    return out;
}

void Speller::learn(const QString &word)
{
    if (!m_dict || word.trimmed().isEmpty())
        return;
    m_dict->add(encode(word).toStdString());
    m_known.clear();
    ++m_revision;
    QFile own(wordsFile());
    QByteArray all = own.open(QIODevice::ReadOnly) ? own.readAll() : QByteArray();
    if (!all.isEmpty() && !all.endsWith('\n'))
        all += '\n';
    QDir().mkpath(QFileInfo(wordsFile()).absolutePath());
    QSaveFile out(wordsFile());
    if (out.open(QIODevice::WriteOnly)) {
        out.write(all + word.trimmed().toUtf8() + '\n');
        out.commit();
    }
}

QStringList Speller::installed()
{
    QStringList out;
    for (const QString &d : dictDirs()) {
        const QStringList all = QDir(d).entryList({QStringLiteral("*.dic")}, QDir::Files, QDir::Name);
        for (const QString &f : all) {
            const QString name = f.chopped(4);
            if (!out.contains(name) && !name.startsWith(QLatin1String("hyph")) && QFileInfo::exists(d + u'/' + name + QStringLiteral(".aff")))
                out.append(name);
        }
    }
    out.sort();
    return out;
}

} // namespace uqword
