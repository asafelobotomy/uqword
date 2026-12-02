// The line-number gutter beside an editor: paints only the numbers of the lines in view, at the
// height of each line's first row (a wrapped line gets one number). QML: `LineNumbers`.
#pragma once

#include <QColor>
#include <QFont>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QQuickTextDocument>
#include <QtQml/qqmlregistration.h>

namespace uqword {

class LineNumbers : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY changed)
    /// Where the document's top is, in this item's coordinates (padding minus the scroll).
    Q_PROPERTY(qreal offsetY READ offsetY WRITE setOffsetY NOTIFY changed)
    Q_PROPERTY(int currentLine READ currentLine WRITE setCurrentLine NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)
    Q_PROPERTY(QColor currentColor MEMBER m_currentColor NOTIFY changed)
    Q_PROPERTY(QFont font MEMBER m_font NOTIFY changed)
    /// The width the widest number needs, plus padding.
    Q_PROPERTY(qreal neededWidth READ neededWidth NOTIFY neededWidthChanged)

public:
    explicit LineNumbers(QQuickItem *parent = nullptr);
    QQuickTextDocument *document() const { return m_document; }
    void setDocument(QQuickTextDocument *d);
    qreal offsetY() const { return m_offsetY; }
    void setOffsetY(qreal y);
    int currentLine() const { return m_current; }
    void setCurrentLine(int l);
    qreal neededWidth() const;
    void paint(QPainter *p) override;

signals:
    void changed();
    void neededWidthChanged();

private:
    QPointer<QQuickTextDocument> m_document;
    qreal m_offsetY = 0;
    int m_current = -1;
    QColor m_color{Qt::gray};
    QColor m_currentColor{Qt::white};
    QFont m_font;
    int m_digits = 1;
};

} // namespace uqword
