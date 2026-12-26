// Several cursors in one editor: the text area keeps its own cursor, and this holds the others,
// draws them over the text (like SpellMarks) and makes what is typed, erased or moved happen at
// every one of them, as one undo step. The text area's cursor is passed in by the caller.
#pragma once

#include <QColor>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QQuickTextDocument>
#include <QTextCursor>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace uqword {

class MoreCursors : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY changed)
    Q_PROPERTY(qreal originX MEMBER m_originX NOTIFY changed)
    Q_PROPERTY(qreal originY MEMBER m_originY NOTIFY changed)
    Q_PROPERTY(qreal viewTop MEMBER m_viewTop NOTIFY changed)
    Q_PROPERTY(qreal viewHeight MEMBER m_viewHeight NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)
    Q_PROPERTY(QColor selectionColor MEMBER m_selection NOTIFY changed)
    /// How many cursors there are besides the text area's own.
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    explicit MoreCursors(QQuickItem *parent = nullptr);
    QQuickTextDocument *document() const { return m_document; }
    void setDocument(QQuickTextDocument *d);
    int count() const { return int(m_cursors.size()); }
    void paint(QPainter *p) override;

    /// A cursor at `position`, or the one there taken away. Never one on `main`.
    Q_INVOKABLE void toggleAt(int position, int main);
    /// The next place the selected text [mainStart, mainEnd) stands, selected by a new cursor:
    /// {at} where, or {none: true}. Without a selection: {start, end} of the word to select.
    Q_INVOKABLE QVariantMap addNext(int mainStart, int mainEnd);
    /// A cursor one line below (`direction` 1) the lowest one, or above (-1) the highest, in the
    /// same column. False at the document's edge.
    Q_INVOKABLE bool addLine(int main, int direction);
    Q_INVOKABLE void clear();
    /// `text` written at every cursor in place of what it selects; where the main cursor is then.
    Q_INVOKABLE int type(int mainStart, int mainEnd, const QString &text);
    /// What the clipboard holds, written at every cursor.
    Q_INVOKABLE int paste(int mainStart, int mainEnd);
    /// Backspace (or Delete with `forward`) at every cursor; where the main cursor is then.
    Q_INVOKABLE int erase(int mainStart, int mainEnd, bool forward);
    /// An arrow key, Home or End (a Qt::Key) for the other cursors; `select` with Shift held,
    /// `words` with Ctrl. The text area moves its own.
    Q_INVOKABLE void move(int key, bool select, bool words);
    /// [anchor, position, anchor, position...] in the order they were made (for tests).
    Q_INVOKABLE QVariantList places() const;

signals:
    void changed();

private:
    QTextDocument *doc() const;
    void tidy(int main);
    QPointer<QQuickTextDocument> m_document;
    QList<QTextCursor> m_cursors;
    int m_typedAt = -1; // the document's revision after the last letter typed here
    qreal m_originX = 0, m_originY = 0, m_viewTop = 0, m_viewHeight = 0;
    QColor m_color{Qt::white}, m_selection{Qt::blue};
};

} // namespace uqword
