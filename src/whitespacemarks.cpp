#include "whitespacemarks.h"

#include <QAbstractTextDocumentLayout>
#include <QFontMetricsF>
#include <QPainter>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>

namespace uqword {

WhitespaceMarks::WhitespaceMarks(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    connect(this, &WhitespaceMarks::changed, this, [this] { update(); });
    connect(this, &QQuickItem::visibleChanged, this, [this] { update(); });
}

void WhitespaceMarks::setDocument(QQuickTextDocument *d)
{
    if (d == m_document)
        return;
    if (m_document && m_document->textDocument())
        disconnect(m_document->textDocument(), nullptr, this, nullptr);
    m_document = d;
    if (QTextDocument *doc = d ? d->textDocument() : nullptr) {
        connect(doc, &QTextDocument::contentsChanged, this, [this] { update(); });
        if (auto *layout = doc->documentLayout())
            connect(layout, &QAbstractTextDocumentLayout::documentSizeChanged, this, [this] { update(); });
    }
    emit changed();
}

void WhitespaceMarks::paint(QPainter *p)
{
    QTextDocument *doc = m_document ? m_document->textDocument() : nullptr;
    if (!doc || !isVisible())
        return;
    QAbstractTextDocumentLayout *layout = doc->documentLayout();
    p->setFont(m_font);
    p->setPen(m_color);
    const QFontMetricsF fm(m_font);
    const qreal top = m_viewTop - m_originY, bottom = top + m_viewHeight;
    const int pos = layout->hitTest(QPointF(1, qMax<qreal>(0, top)), Qt::FuzzyHit);
    QTextBlock block = doc->findBlock(qMax(0, pos));
    if (!block.isValid())
        block = doc->firstBlock();
    const QString dot = QStringLiteral("·"), arrow = QStringLiteral("→"), pilcrow = QStringLiteral("¶");
    for (; block.isValid(); block = block.next()) {
        const QRectF r = layout->blockBoundingRect(block);
        if (r.top() > bottom)
            break;
        QTextLayout *tl = block.layout();
        if (r.bottom() < top || !tl || tl->lineCount() == 0)
            continue;
        const QPointF at(m_originX + r.left(), m_originY + r.top() - m_viewTop);
        const QString text = block.text();
        for (int i = 0; i < text.size(); ++i) {
            const QChar c = text.at(i);
            if (c != u' ' && c != u'\t')
                continue;
            const QTextLine line = tl->lineForTextPosition(i);
            if (!line.isValid())
                continue;
            const qreal x1 = line.cursorToX(i), x2 = line.cursorToX(i + 1);
            const QString &mark = c == u' ' ? dot : arrow;
            const qreal x = c == u' ' ? (x1 + x2 - fm.horizontalAdvance(mark)) / 2 : x1 + 1;
            p->drawText(at + QPointF(x, line.y() + line.ascent()), mark);
        }
        // The line end: after the last row's text (the file's last line has none).
        if (block.next().isValid()) {
            const QTextLine last = tl->lineAt(tl->lineCount() - 1);
            p->drawText(at + QPointF(last.naturalTextWidth() + last.x() + 2, last.y() + last.ascent()), pilcrow);
        }
    }
}

} // namespace uqword
