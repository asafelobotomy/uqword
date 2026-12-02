// "Show spaces and line ends": dots for spaces, arrows for tabs and ¶ at each line end, painted
// over an editor's text (QQuickTextEdit ignores QTextOption's own marks). It sits inside the
// TextArea, placed over the part in view (y = viewTop), and paints only those lines. QML: `WhitespaceMarks`.
#pragma once

#include <QColor>
#include <QFont>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QQuickTextDocument>
#include <QtQml/qqmlregistration.h>

namespace uqword {

class WhitespaceMarks : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY changed)
    /// Where the document's top-left is in this item (the text area's padding).
    Q_PROPERTY(qreal originX MEMBER m_originX NOTIFY changed)
    Q_PROPERTY(qreal originY MEMBER m_originY NOTIFY changed)
    /// The scroll (this item's y in the TextArea) and the view's height.
    Q_PROPERTY(qreal viewTop MEMBER m_viewTop NOTIFY changed)
    Q_PROPERTY(qreal viewHeight MEMBER m_viewHeight NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)
    Q_PROPERTY(QFont font MEMBER m_font NOTIFY changed)

public:
    explicit WhitespaceMarks(QQuickItem *parent = nullptr);
    QQuickTextDocument *document() const { return m_document; }
    void setDocument(QQuickTextDocument *d);
    void paint(QPainter *p) override;

signals:
    void changed();

private:
    QPointer<QQuickTextDocument> m_document;
    qreal m_originX = 0, m_originY = 0, m_viewTop = 0, m_viewHeight = 0;
    QColor m_color{Qt::gray};
    QFont m_font;
};

} // namespace uqword
