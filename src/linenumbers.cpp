#include "linenumbers.h"

#include <QAbstractTextDocumentLayout>
#include <QFontMetricsF>
#include <QPainter>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>

namespace uqword {

LineNumbers::LineNumbers(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    connect(this, &LineNumbers::changed, this, [this] { update(); });
    connect(this, &QQuickItem::heightChanged, this, [this] { update(); });
}

void LineNumbers::setDocument(QQuickTextDocument *d)
{
    if (d == m_document)
        return;
    if (m_document && m_document->textDocument())
        disconnect(m_document->textDocument(), nullptr, this, nullptr);
    m_document = d;
    if (QTextDocument *doc = d ? d->textDocument() : nullptr) {
        connect(doc, &QTextDocument::contentsChanged, this, [this] { update(); });
        connect(doc, &QTextDocument::blockCountChanged, this, [this](int n) {
            const int digits = qMax(2, int(QString::number(n).size()));
            if (digits != m_digits) {
                m_digits = digits;
                emit neededWidthChanged();
            }
            update();
        });
        if (auto *layout = doc->documentLayout())
            connect(layout, &QAbstractTextDocumentLayout::documentSizeChanged, this, [this] { update(); });
        m_digits = qMax(2, int(QString::number(doc->blockCount()).size()));
        emit neededWidthChanged();
    }
    emit changed();
}

void LineNumbers::setOffsetY(qreal y)
{
    if (qFuzzyCompare(y, m_offsetY))
        return;
    m_offsetY = y;
    emit changed();
}

void LineNumbers::setCurrentLine(int l)
{
    if (l == m_current)
        return;
    m_current = l;
    emit changed();
}

qreal LineNumbers::neededWidth() const
{
    return QFontMetricsF(m_font).horizontalAdvance(QString(m_digits, u'8')) + 20;
}

void LineNumbers::paint(QPainter *p)
{
    QTextDocument *doc = m_document ? m_document->textDocument() : nullptr;
    if (!doc)
        return;
    QAbstractTextDocumentLayout *layout = doc->documentLayout();
    p->setFont(m_font);
    const QFontMetricsF fm(m_font);
    const qreal right = width() - 10;
    // The first line in view, from the layout (no walk from the top of a long file).
    int pos = layout->hitTest(QPointF(1, qMax<qreal>(0, -m_offsetY)), Qt::FuzzyHit);
    QTextBlock block = doc->findBlock(qMax(0, pos));
    if (!block.isValid())
        block = doc->firstBlock();
    for (; block.isValid(); block = block.next()) {
        const QRectF r = layout->blockBoundingRect(block);
        const qreal top = r.top() + m_offsetY;
        if (top > height())
            break;
        if (r.bottom() + m_offsetY < 0)
            continue;
        // The baseline of the line's first row, so the number sits level with its text.
        qreal ascent = fm.ascent();
        qreal y = top;
        if (QTextLayout *tl = block.layout(); tl && tl->lineCount() > 0) {
            ascent = tl->lineAt(0).ascent();
            y += tl->lineAt(0).y();
        }
        const bool current = block.blockNumber() == m_current;
        p->setPen(current ? m_currentColor : m_color);
        const QString n = QString::number(block.blockNumber() + 1);
        p->drawText(QPointF(right - fm.horizontalAdvance(n), y + ascent), n);
    }
}

} // namespace uqword
