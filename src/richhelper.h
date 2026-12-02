// The formatting of a rich text document (RichView.qml): bold, italic, underline, strike-through,
// font, size, colours, alignment, headings, lists and indents on the selection (or the word at the
// cursor), what the text at the cursor looks like for the toolbar, and saving it. QML: `RichHelper`.
#pragma once

#include <QColor>
#include <QPointer>
#include <QQuickTextDocument>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QTextCursor;
class QTextDocument;

namespace uqword {

class RichHelper : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *document MEMBER m_document NOTIFY documentChanged)

public:
    explicit RichHelper(QObject *parent = nullptr);

    /// "bold", "italic", "underline" or "strike" on or off over [start, end).
    Q_INVOKABLE void toggle(int start, int end, const QString &what);
    Q_INVOKABLE void setFamily(int start, int end, const QString &family);
    Q_INVOKABLE void setSize(int start, int end, qreal points);
    /// Text colour, or with `background` the highlight; an invalid colour takes it off.
    Q_INVOKABLE void setColor(int start, int end, const QColor &color, bool background);
    /// "left", "center", "right" or "justify" for the touched paragraphs.
    Q_INVOKABLE void setAlign(int start, int end, const QString &align);
    /// Heading 1 to 3, or 0 for body text, for the touched paragraphs.
    Q_INVOKABLE void setHeading(int start, int end, int level);
    /// "bullet", "number" or "none" for the touched paragraphs.
    Q_INVOKABLE void setList(int start, int end, const QString &kind);
    Q_INVOKABLE void indent(int start, int end, int delta);
    /// Plain body text again: no character formatting, left aligned, no heading or list.
    Q_INVOKABLE void clear(int start, int end);
    /// What the text at `position` looks like: bold, italic, underline, strike, family, size,
    /// color, align, heading, list.
    Q_INVOKABLE QVariantMap formatAt(int position) const;
    /// Saves as .odt (or .html by the name); "" when it worked.
    Q_INVOKABLE QString save(const QString &path) const;
    /// The plain text, for counting words.
    Q_INVOKABLE QString plainText() const;

signals:
    void documentChanged();
    /// A change made here (the toolbar reads formatAt again).
    void formatChanged();

private:
    QTextDocument *doc() const { return m_document ? m_document->textDocument() : nullptr; }
    /// [start, end), or the word at start when they are equal.
    QTextCursor span(int start, int end) const;
    QTextCursor blocks(int start, int end) const;
    QPointer<QQuickTextDocument> m_document;
};

} // namespace uqword
