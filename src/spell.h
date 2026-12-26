// Spell check: one hunspell dictionary for the window (`Speller`), and the red lines under the
// words it doesn't know, painted over an editor's text like WhitespaceMarks (`SpellMarks`).
// Only the lines in view are checked, each word once (answers are kept), so a long file costs
// nothing until it is scrolled.
#pragma once

#include <QColor>
#include <QHash>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QQuickTextDocument>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <memory>

class Hunspell;

namespace uqword {

/// A word in a line of text: where it starts and how long it is.
struct WordSpan {
    int start;
    int length;
};
/// The words of `line` worth checking: letters with ' or ’ inside. Left out are words with
/// digits or an inner capital (iPhone, XMLHttp), all-capital words, addresses (a/b, a@b, a.b,
/// http…) and, with `markdown`, `code` and [[links]].
QList<WordSpan> wordsIn(const QString &line, bool markdown);

class Speller {
public:
    /// The window's speller for `language` ("" = the system's language): made on first use.
    static Speller &get(const QString &language);
    ~Speller();

    /// False when no dictionary was found: nothing is marked then.
    bool available() const { return m_dict != nullptr; }
    /// The dictionary in use ("en_GB"), or "".
    QString language() const { return m_language; }
    bool knows(const QString &word);
    QStringList suggest(const QString &word);
    /// Adds a word for good (uqword/words.txt in the config folder).
    void learn(const QString &word);
    /// Dictionaries installed, as their names ("en_GB", "de_DE").
    static QStringList installed();
    /// Counts up when the answers change (a learnt word): marks are painted again.
    int revision() const { return m_revision; }

private:
    explicit Speller(const QString &language);
    QByteArray encode(const QString &word) const;

    std::unique_ptr<Hunspell> m_dict;
    QString m_language;
    QByteArray m_encoding;
    QHash<QString, bool> m_known;
    int m_revision = 0;
};

class SpellMarks : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY changed)
    Q_PROPERTY(qreal originX MEMBER m_originX NOTIFY changed)
    Q_PROPERTY(qreal originY MEMBER m_originY NOTIFY changed)
    Q_PROPERTY(qreal viewTop MEMBER m_viewTop NOTIFY changed)
    Q_PROPERTY(qreal viewHeight MEMBER m_viewHeight NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)
    /// The setting `spell_language`: "" for the system's.
    Q_PROPERTY(QString language MEMBER m_language NOTIFY changed)
    Q_PROPERTY(bool markdown MEMBER m_markdown NOTIFY changed)
    /// False when no dictionary is installed for the language.
    Q_PROPERTY(bool available READ available NOTIFY changed)

public:
    explicit SpellMarks(QQuickItem *parent = nullptr);
    QQuickTextDocument *document() const { return m_document; }
    void setDocument(QQuickTextDocument *d);
    bool available() const;
    void paint(QPainter *p) override;

    /// The word at a position: {word, start, end, wrong}; word "" when there is none.
    Q_INVOKABLE QVariantMap wordAt(int position) const;
    /// Up to eight spellings the dictionary offers for a word.
    Q_INVOKABLE QStringList suggest(const QString &word) const;
    Q_INVOKABLE void learn(const QString &word);
    /// Where the next unknown word after `from` starts (wrapping round), or -1.
    Q_INVOKABLE int nextWrong(int from) const;

signals:
    void changed();

private:
    QPointer<QQuickTextDocument> m_document;
    qreal m_originX = 0, m_originY = 0, m_viewTop = 0, m_viewHeight = 0;
    QColor m_color{Qt::red};
    QString m_language;
    bool m_markdown = false;
};

} // namespace uqword
