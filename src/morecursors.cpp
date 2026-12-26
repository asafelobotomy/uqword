#include "morecursors.h"

#include <QAbstractTextDocumentLayout>
#include <QClipboard>
#include <QGuiApplication>
#include <QPainter>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>

namespace uqword {

namespace {
QTextCursor cursorAt(QTextDocument *doc, int anchor, int position)
{
    const int max = doc->characterCount() - 1;
    QTextCursor c(doc);
    c.setPosition(qBound(0, anchor, max));
    c.setPosition(qBound(0, position, max), QTextCursor::KeepAnchor);
    return c;
}
} // namespace

MoreCursors::MoreCursors(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    connect(this, &MoreCursors::changed, this, [this] { update(); });
}

QTextDocument *MoreCursors::doc() const { return m_document ? m_document->textDocument() : nullptr; }

void MoreCursors::setDocument(QQuickTextDocument *d)
{
    if (d == m_document)
        return;
    if (QTextDocument *old = doc())
        disconnect(old, nullptr, this, nullptr);
    m_cursors.clear();
    m_document = d;
    if (QTextDocument *now = doc())
        connect(now, &QTextDocument::contentsChanged, this, [this] { update(); });
    emit changed();
}

// Two cursors that came to stand in one place are one; none stands on the main one.
void MoreCursors::tidy(int main)
{
    QList<QTextCursor> kept;
    for (const QTextCursor &c : std::as_const(m_cursors)) {
        bool twice = c.position() == main && !c.hasSelection();
        for (const QTextCursor &k : std::as_const(kept))
            twice = twice || (k.position() == c.position() && k.anchor() == c.anchor());
        if (!twice)
            kept.append(c);
    }
    m_cursors = kept;
    emit changed();
}

void MoreCursors::toggleAt(int position, int main)
{
    QTextDocument *d = doc();
    if (!d || position == main)
        return;
    for (qsizetype i = 0; i < m_cursors.size(); ++i) {
        if (m_cursors.at(i).position() == position) {
            m_cursors.removeAt(i);
            emit changed();
            return;
        }
    }
    m_cursors.append(cursorAt(d, position, position));
    emit changed();
}

QVariantMap MoreCursors::addNext(int mainStart, int mainEnd)
{
    QTextDocument *d = doc();
    if (!d)
        return {};
    if (mainStart == mainEnd) {
        QTextCursor c = cursorAt(d, mainStart, mainStart);
        c.select(QTextCursor::WordUnderCursor);
        return {{QStringLiteral("start"), c.selectionStart()}, {QStringLiteral("end"), c.selectionEnd()}};
    }
    const QString needle = cursorAt(d, mainStart, mainEnd).selectedText();
    int from = mainEnd;
    for (const QTextCursor &c : std::as_const(m_cursors))
        from = qMax(from, c.selectionEnd());
    const auto taken = [&](int start) {
        bool is = start == mainStart;
        for (const QTextCursor &c : std::as_const(m_cursors))
            is = is || c.selectionStart() == start;
        return is;
    };
    // Forward from the last one, then once round from the top.
    for (int round = 0; round < 2; ++round) {
        QTextCursor found = d->find(needle, round == 0 ? from : 0, QTextDocument::FindCaseSensitively);
        while (!found.isNull() && taken(found.selectionStart()))
            found = d->find(needle, found.selectionEnd(), QTextDocument::FindCaseSensitively);
        if (!found.isNull()) {
            m_cursors.append(found);
            emit changed();
            return {{QStringLiteral("at"), found.selectionStart()}};
        }
    }
    return {{QStringLiteral("none"), true}};
}

bool MoreCursors::addLine(int main, int direction)
{
    QTextDocument *d = doc();
    if (!d)
        return false;
    // From the lowest (or highest) cursor there is, in the main cursor's column.
    int edge = main;
    for (const QTextCursor &c : std::as_const(m_cursors))
        edge = direction > 0 ? qMax(edge, c.position()) : qMin(edge, c.position());
    const QTextBlock mainBlock = d->findBlock(main);
    const QTextBlock next = direction > 0 ? d->findBlock(edge).next() : d->findBlock(edge).previous();
    if (!next.isValid())
        return false;
    const int column = qMin(main - mainBlock.position(), next.length() - 1);
    m_cursors.append(cursorAt(d, next.position() + column, next.position() + column));
    emit changed();
    return true;
}

void MoreCursors::clear()
{
    if (m_cursors.isEmpty())
        return;
    m_cursors.clear();
    emit changed();
}

int MoreCursors::type(int mainStart, int mainEnd, const QString &text)
{
    QTextDocument *d = doc();
    if (!d)
        return mainEnd;
    QTextCursor main = cursorAt(d, mainStart, mainEnd);
    // Letters typed one after another undo together, as a word does with one cursor.
    if (m_typedAt == d->revision() && text.size() == 1 && !text.at(0).isSpace())
        main.joinPreviousEditBlock();
    else
        main.beginEditBlock();
    for (QTextCursor &c : m_cursors)
        c.insertText(text);
    main.insertText(text);
    main.endEditBlock();
    m_typedAt = d->revision();
    tidy(main.position());
    return main.position();
}

int MoreCursors::paste(int mainStart, int mainEnd)
{
    const QString text = QGuiApplication::clipboard()->text();
    return text.isEmpty() ? mainEnd : type(mainStart, mainEnd, text);
}

int MoreCursors::erase(int mainStart, int mainEnd, bool forward)
{
    QTextDocument *d = doc();
    if (!d)
        return mainEnd;
    QTextCursor main = cursorAt(d, mainStart, mainEnd);
    const auto one = [forward](QTextCursor &c) {
        if (c.hasSelection())
            c.removeSelectedText();
        else if (forward)
            c.deleteChar();
        else
            c.deletePreviousChar();
    };
    main.beginEditBlock();
    for (QTextCursor &c : m_cursors)
        one(c);
    one(main);
    main.endEditBlock();
    tidy(main.position());
    return main.position();
}

void MoreCursors::move(int key, bool select, bool words)
{
    QTextCursor::MoveOperation op;
    switch (key) {
    case Qt::Key_Left: op = words ? QTextCursor::WordLeft : QTextCursor::Left; break;
    case Qt::Key_Right: op = words ? QTextCursor::WordRight : QTextCursor::Right; break;
    case Qt::Key_Up: op = QTextCursor::Up; break;
    case Qt::Key_Down: op = QTextCursor::Down; break;
    case Qt::Key_Home: op = QTextCursor::StartOfLine; break;
    case Qt::Key_End: op = QTextCursor::EndOfLine; break;
    default: return;
    }
    for (QTextCursor &c : m_cursors) {
        // Left or Right with a selection and no Shift goes to that end of it, as the main one does.
        if (c.hasSelection() && !select && !words && (key == Qt::Key_Left || key == Qt::Key_Right))
            c.setPosition(key == Qt::Key_Left ? c.selectionStart() : c.selectionEnd());
        else
            c.movePosition(op, select ? QTextCursor::KeepAnchor : QTextCursor::MoveAnchor);
    }
    tidy(-1);
}

QVariantList MoreCursors::places() const
{
    QVariantList out;
    for (const QTextCursor &c : m_cursors)
        out << c.anchor() << c.position();
    return out;
}

void MoreCursors::paint(QPainter *p)
{
    QTextDocument *d = doc();
    if (!d || m_cursors.isEmpty())
        return;
    QAbstractTextDocumentLayout *layout = d->documentLayout();
    const qreal top = m_viewTop - m_originY, bottom = top + m_viewHeight;
    for (const QTextCursor &c : std::as_const(m_cursors)) {
        // The selection, row by row, and the cursor's own line on its row.
        for (int i = c.selectionStart(), guard = 0; guard < 10000; ++guard) {
            const QTextBlock block = d->findBlock(i);
            const QTextLayout *tl = block.layout();
            const QTextLine line = tl ? tl->lineForTextPosition(i - block.position()) : QTextLine();
            if (!line.isValid())
                break;
            const QRectF r = layout->blockBoundingRect(block);
            const QPointF at(m_originX + r.left(), m_originY + r.top() - m_viewTop + line.y());
            const int rowEnd = block.position() + line.textStart() + line.textLength();
            const int end = qMin(c.selectionEnd(), rowEnd);
            const auto x = [&](int position) { return at.x() + line.cursorToX(position - block.position()); };
            if (r.bottom() >= top && r.top() <= bottom) {
                if (end > i)
                    p->fillRect(QRectF(x(i), at.y(), x(end) - x(i), line.height()), m_selection);
                if (c.position() >= i && c.position() <= end)
                    p->fillRect(QRectF(x(c.position()), at.y(), 2, line.height()), m_color);
            }
            if (c.selectionEnd() <= rowEnd)
                break;
            const bool lastRow = line.lineNumber() + 1 >= tl->lineCount();
            i = lastRow ? block.position() + block.length() : rowEnd;
        }
    }
}

} // namespace uqword
