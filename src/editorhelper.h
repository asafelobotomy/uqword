// What one editor tab needs from C++: syntax highlighting on its TextArea's document, find and
// replace, edits that undo in one step, and line/column lookups. QML: `EditorHelper`.
#pragma once

#include <QObject>
#include <QPointer>
#include <QQuickTextDocument>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace KSyntaxHighlighting {
class SyntaxHighlighter;
}

namespace uqword {

class EditorHelper : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY documentChanged)
    /// A syntax definition's name ("Markdown", "C++"...); "" for plain text.
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(int lineCount READ lineCount NOTIFY lineCountChanged)
    /// Code colours on (false for rich text, whose own colours they would cover).
    Q_PROPERTY(bool syntax READ syntax WRITE setSyntax NOTIFY syntaxChanged)

public:
    explicit EditorHelper(QObject *parent = nullptr);
    ~EditorHelper() override;

    QQuickTextDocument *document() const { return m_document; }
    void setDocument(QQuickTextDocument *d);
    QString language() const { return m_language; }
    void setLanguage(const QString &name);
    int lineCount() const;
    bool syntax() const { return m_syntax; }
    void setSyntax(bool on);

    /// Colours the whole document again.
    Q_INVOKABLE void rehighlight();
    /// Replaces [start, end) with `text` as one undo step.
    Q_INVOKABLE void replaceRange(int start, int end, const QString &text);
    /// Every match as [start, length, start, length...], at most 100000. `opts`: {caseSensitive,
    /// wholeWord, regex}.
    Q_INVOKABLE QVariantList findAll(const QString &query, const QVariantMap &opts) const;
    /// The next match from `from`: {start, end, index (1-based), count}, or start -1.
    Q_INVOKABLE QVariantMap findNext(const QString &query, const QVariantMap &opts, int from,
                                     bool backward) const;
    /// The match at [start, end) replaced (regex groups filled in). Returns where the text after
    /// it starts, or -1 when [start, end) isn't a match.
    Q_INVOKABLE int replaceOne(const QString &query, const QString &replacement,
                               const QVariantMap &opts, int start, int end);
    /// Every match replaced as one undo step; how many.
    Q_INVOKABLE int replaceAll(const QString &query, const QString &replacement, const QVariantMap &opts);
    /// "" when the query is fine, else why the regular expression is wrong.
    Q_INVOKABLE QString queryError(const QString &query, const QVariantMap &opts) const;

    /// 0-based line of a position, its 0-based column, and a line's start position.
    Q_INVOKABLE int lineOf(int position) const;
    Q_INVOKABLE int columnOf(int position) const;
    Q_INVOKABLE int positionOfLine(int line) const;
    /// The text of the lines [first, last] (0-based) and where they start and end.
    Q_INVOKABLE QVariantMap linesAround(int start, int end) const;
    /// The bracket matching the one at or before `position`, or -1.
    Q_INVOKABLE int matchingBracket(int position) const;

signals:
    void documentChanged();
    void languageChanged();
    void lineCountChanged();
    void syntaxChanged();

private:
    void applyDefinition();
    QPointer<QQuickTextDocument> m_document;
    KSyntaxHighlighting::SyntaxHighlighter *m_highlighter = nullptr;
    QString m_language;
    int m_lastLineCount = 0;
    bool m_syntax = true;
};

} // namespace uqword
