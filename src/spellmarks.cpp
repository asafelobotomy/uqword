#include "spell.h"

#include <QAbstractTextDocumentLayout>
#include <QPainter>
#include <QPainterPath>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>

namespace uqword {

namespace {
// Lines inside a ``` fence are code: `fenced` is carried from block to block.
bool fenceLine(const QString &text) { return text.trimmed().startsWith(QLatin1String("```")); }

bool insideFence(const QTextBlock &block)
{
    bool in = false;
    for (QTextBlock b = block.document()->firstBlock(); b.isValid() && b != block; b = b.next()) {
        if (fenceLine(b.text()))
            in = !in;
    }
    return in;
}

void squiggle(QPainter *p, qreal x1, qreal x2, qreal y)
{
    QPainterPath path(QPointF(x1, y));
    bool up = true;
    for (qreal x = x1; x < x2; x += 2, up = !up)
        path.lineTo(qMin(x + 2, x2), y + (up ? -1.5 : 0));
    p->drawPath(path);
}
} // namespace

SpellMarks::SpellMarks(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    connect(this, &SpellMarks::changed, this, [this] { update(); });
    connect(this, &QQuickItem::visibleChanged, this, [this] { update(); });
}

void SpellMarks::setDocument(QQuickTextDocument *d)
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

bool SpellMarks::available() const { return Speller::get(m_language).available(); }

void SpellMarks::paint(QPainter *p)
{
    QTextDocument *doc = m_document ? m_document->textDocument() : nullptr;
    Speller &speller = Speller::get(m_language);
    if (!doc || !isVisible() || !speller.available())
        return;
    QAbstractTextDocumentLayout *layout = doc->documentLayout();
    QPen pen(m_color);
    pen.setWidthF(1.1);
    p->setPen(pen);
    const qreal top = m_viewTop - m_originY, bottom = top + m_viewHeight;
    const int pos = layout->hitTest(QPointF(1, qMax<qreal>(0, top)), Qt::FuzzyHit);
    QTextBlock block = doc->findBlock(qMax(0, pos));
    if (!block.isValid())
        block = doc->firstBlock();
    bool fenced = m_markdown && insideFence(block);
    for (; block.isValid(); block = block.next()) {
        const QRectF r = layout->blockBoundingRect(block);
        if (r.top() > bottom)
            break;
        const QString text = block.text();
        if (m_markdown && fenceLine(text)) {
            fenced = !fenced;
            continue;
        }
        QTextLayout *tl = block.layout();
        if (fenced || r.bottom() < top || !tl || tl->lineCount() == 0)
            continue;
        const QPointF at(m_originX + r.left(), m_originY + r.top() - m_viewTop);
        for (const WordSpan &w : wordsIn(text, m_markdown)) {
            if (speller.knows(text.mid(w.start, w.length)))
                continue;
            // A word broken over two rows is underlined on each.
            for (int i = w.start; i < w.start + w.length;) {
                const QTextLine line = tl->lineForTextPosition(i);
                if (!line.isValid())
                    break;
                const int end = qMin(w.start + w.length, line.textStart() + line.textLength());
                squiggle(p, at.x() + line.cursorToX(i), at.x() + line.cursorToX(end), at.y() + line.y() + line.ascent() + 3);
                i = qMax(end, i + 1);
            }
        }
    }
}

QVariantMap SpellMarks::wordAt(int position) const
{
    QVariantMap out{{QStringLiteral("word"), QString()}, {QStringLiteral("wrong"), false}};
    QTextDocument *doc = m_document ? m_document->textDocument() : nullptr;
    if (!doc)
        return out;
    const QTextBlock block = doc->findBlock(position);
    if (!block.isValid() || (m_markdown && (fenceLine(block.text()) || insideFence(block))))
        return out;
    const int at = position - block.position();
    const QString text = block.text();
    for (const WordSpan &w : wordsIn(text, m_markdown)) {
        if (at < w.start || at > w.start + w.length)
            continue;
        const QString word = text.mid(w.start, w.length);
        out[QStringLiteral("word")] = word;
        out[QStringLiteral("start")] = block.position() + w.start;
        out[QStringLiteral("end")] = block.position() + w.start + w.length;
        out[QStringLiteral("wrong")] = !Speller::get(m_language).knows(word);
        break;
    }
    return out;
}

QStringList SpellMarks::suggest(const QString &word) const { return Speller::get(m_language).suggest(word); }

void SpellMarks::learn(const QString &word)
{
    Speller::get(m_language).learn(word);
    update();
}

int SpellMarks::nextWrong(int from) const
{
    QTextDocument *doc = m_document ? m_document->textDocument() : nullptr;
    Speller &speller = Speller::get(m_language);
    if (!doc || !speller.available())
        return -1;
    int first = -1;
    bool fenced = false;
    for (QTextBlock b = doc->firstBlock(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        if (m_markdown && fenceLine(text)) {
            fenced = !fenced;
            continue;
        }
        if (fenced)
            continue;
        for (const WordSpan &w : wordsIn(text, m_markdown)) {
            if (speller.knows(text.mid(w.start, w.length)))
                continue;
            const int at = b.position() + w.start;
            if (at > from)
                return at;
            if (first < 0)
                first = at;
        }
    }
    return first;
}

} // namespace uqword
