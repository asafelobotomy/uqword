#include "richhelper.h"

#include "odt.h"

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>

namespace uqword {

RichHelper::RichHelper(QObject *parent) : QObject(parent) {}

QTextCursor RichHelper::span(int start, int end) const
{
    QTextCursor c(doc());
    const int max = qMax(0, doc()->characterCount() - 1);
    c.setPosition(qBound(0, qMin(start, end), max));
    if (start == end) {
        c.movePosition(QTextCursor::StartOfWord);
        c.movePosition(QTextCursor::EndOfWord, QTextCursor::KeepAnchor);
    } else {
        c.setPosition(qBound(0, qMax(start, end), max), QTextCursor::KeepAnchor);
    }
    return c;
}

QTextCursor RichHelper::blocks(int start, int end) const
{
    QTextCursor c(doc());
    const int max = qMax(0, doc()->characterCount() - 1);
    c.setPosition(qBound(0, qMin(start, end), max));
    c.movePosition(QTextCursor::StartOfBlock);
    c.setPosition(qBound(0, qMax(start, end), max), QTextCursor::KeepAnchor);
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    return c;
}

void RichHelper::toggle(int start, int end, const QString &what)
{
    if (!doc())
        return;
    QTextCursor c = span(start, end);
    const QTextCharFormat now = c.hasSelection() ? c.charFormat() : QTextCharFormat();
    QTextCharFormat f;
    if (what == QLatin1String("bold"))
        f.setFontWeight(now.fontWeight() >= QFont::DemiBold ? QFont::Normal : QFont::Bold);
    else if (what == QLatin1String("italic"))
        f.setFontItalic(!now.fontItalic());
    else if (what == QLatin1String("underline"))
        f.setFontUnderline(!now.fontUnderline());
    else if (what == QLatin1String("strike"))
        f.setFontStrikeOut(!now.fontStrikeOut());
    c.mergeCharFormat(f);
    emit formatChanged();
}

void RichHelper::setFamily(int start, int end, const QString &family)
{
    if (!doc() || family.isEmpty())
        return;
    QTextCharFormat f;
    f.setFontFamilies({family});
    span(start, end).mergeCharFormat(f);
    emit formatChanged();
}

void RichHelper::setSize(int start, int end, qreal points)
{
    if (!doc() || points < 4 || points > 200)
        return;
    QTextCharFormat f;
    f.setFontPointSize(points);
    span(start, end).mergeCharFormat(f);
    emit formatChanged();
}

void RichHelper::setColor(int start, int end, const QColor &color, bool background)
{
    if (!doc())
        return;
    QTextCursor c = span(start, end);
    const auto prop = background ? QTextFormat::BackgroundBrush : QTextFormat::ForegroundBrush;
    if (color.isValid() && color.alpha() > 0) {
        QTextCharFormat add;
        add.setProperty(prop, QBrush(color));
        c.mergeCharFormat(add);
    } else {
        // Clearing a property needs the whole format set, piece by piece, without it.
        QTextCursor walk(doc());
        walk.beginEditBlock();
        for (int p = c.selectionStart(); p < c.selectionEnd(); ++p) {
            walk.setPosition(p);
            walk.setPosition(p + 1, QTextCursor::KeepAnchor);
            QTextCharFormat one = walk.charFormat();
            one.clearProperty(prop);
            walk.setCharFormat(one);
        }
        walk.endEditBlock();
    }
    emit formatChanged();
}

void RichHelper::setAlign(int start, int end, const QString &align)
{
    if (!doc())
        return;
    QTextBlockFormat f;
    f.setAlignment(align == QLatin1String("center") ? Qt::AlignHCenter
                   : align == QLatin1String("right") ? Qt::AlignRight
                   : align == QLatin1String("justify") ? Qt::AlignJustify : Qt::AlignLeft);
    blocks(start, end).mergeBlockFormat(f);
    emit formatChanged();
}

void RichHelper::setHeading(int start, int end, int level)
{
    if (!doc())
        return;
    QTextCursor c = blocks(start, end);
    c.beginEditBlock();
    QTextBlockFormat b;
    b.setHeadingLevel(qBound(0, level, 6));
    c.mergeBlockFormat(b);
    // Headings are bigger and bold; body text goes back to the document's size.
    static const qreal scale[] = {1.0, 1.8, 1.45, 1.2};
    const qreal base = doc()->defaultFont().pointSizeF() > 0 ? doc()->defaultFont().pointSizeF() : 11;
    QTextCharFormat f;
    f.setFontWeight(level > 0 ? QFont::Bold : QFont::Normal);
    f.setFontPointSize(base * scale[qBound(0, level, 3)]);
    c.mergeCharFormat(f);
    c.endEditBlock();
    emit formatChanged();
}

void RichHelper::setList(int start, int end, const QString &kind)
{
    if (!doc())
        return;
    QTextCursor c = blocks(start, end);
    c.beginEditBlock();
    if (kind == QLatin1String("none")) {
        for (QTextBlock b = doc()->findBlock(c.selectionStart()); b.isValid() && b.position() <= c.selectionEnd();
             b = b.next()) {
            if (QTextList *l = b.textList()) {
                l->remove(b);
                QTextCursor bc(b);
                QTextBlockFormat bf = bc.blockFormat();
                bf.setIndent(0);
                bc.setBlockFormat(bf);
            }
        }
    } else {
        QTextListFormat lf;
        lf.setStyle(kind == QLatin1String("number") ? QTextListFormat::ListDecimal : QTextListFormat::ListDisc);
        c.createList(lf);
    }
    c.endEditBlock();
    emit formatChanged();
}

void RichHelper::indent(int start, int end, int delta)
{
    if (!doc())
        return;
    QTextCursor c = blocks(start, end);
    c.beginEditBlock();
    for (QTextBlock b = doc()->findBlock(c.selectionStart()); b.isValid() && b.position() <= c.selectionEnd();
         b = b.next()) {
        QTextCursor bc(b);
        QTextBlockFormat f = bc.blockFormat();
        f.setIndent(qBound(0, f.indent() + delta, 10));
        bc.setBlockFormat(f);
    }
    c.endEditBlock();
    emit formatChanged();
}

void RichHelper::clear(int start, int end)
{
    if (!doc())
        return;
    QTextCursor c = span(start, end);
    c.beginEditBlock();
    c.setCharFormat(QTextCharFormat());
    QTextCursor b = blocks(start, end);
    b.setBlockFormat(QTextBlockFormat());
    for (QTextBlock blk = doc()->findBlock(b.selectionStart()); blk.isValid() && blk.position() <= b.selectionEnd();
         blk = blk.next())
        if (QTextList *l = blk.textList())
            l->remove(blk);
    c.endEditBlock();
    emit formatChanged();
}

QVariantMap RichHelper::formatAt(int position) const
{
    if (!doc())
        return {};
    QTextCursor c(doc());
    c.setPosition(qBound(0, position, qMax(0, doc()->characterCount() - 1)));
    const QTextCharFormat f = c.charFormat();
    const QTextBlockFormat b = c.blockFormat();
    const Qt::Alignment a = b.alignment() & Qt::AlignHorizontal_Mask;
    const QStringList fams = f.fontFamilies().toStringList();
    QString list = QStringLiteral("none");
    if (QTextList *l = c.currentList())
        list = l->format().style() == QTextListFormat::ListDecimal ? QStringLiteral("number") : QStringLiteral("bullet");
    return {{"bold", f.fontWeight() >= QFont::DemiBold},
            {"italic", f.fontItalic()},
            {"underline", f.fontUnderline()},
            {"strike", f.fontStrikeOut()},
            {"family", fams.isEmpty() ? doc()->defaultFont().family() : fams.first()},
            {"size", f.fontPointSize() > 0 ? f.fontPointSize() : doc()->defaultFont().pointSizeF()},
            {"color", f.hasProperty(QTextFormat::ForegroundBrush) ? f.foreground().color() : QColor()},
            {"align", a & Qt::AlignHCenter ? "center" : a & Qt::AlignRight ? "right"
                      : a & Qt::AlignJustify ? "justify" : "left"},
            {"heading", b.headingLevel()},
            {"list", list}};
}

QString RichHelper::save(const QString &path) const
{
    return writeRich(path, doc());
}

QString RichHelper::plainText() const
{
    return doc() ? doc()->toPlainText() : QString();
}

} // namespace uqword
