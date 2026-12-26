#include "printjob.h"

#include <QAbstractTextDocumentLayout>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QPdfWriter>
#include <QTemporaryFile>
#include <QTextDocument>

namespace uqword {

namespace {
constexpr int kDpi = 300;

QString tempPdf()
{
    QString dir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (dir.isEmpty() || !QFileInfo(dir).isWritable())
        dir = QDir::tempPath();
    QTemporaryFile f(dir + QStringLiteral("/uqword-print-XXXXXX.pdf"));
    f.setAutoRemove(false);
    return f.open() ? f.fileName() : QString();
}
} // namespace

QString textPdf(const QString &text, const QString &kind, const QString &title, const uqprint::Choice &choice,
                const QString &outPath, QString *error)
{
    QPdfWriter pdf(outPath);
    pdf.setResolution(kDpi);
    pdf.setPageLayout(choice.layout);
    pdf.setTitle(title);
    pdf.setCreator(QStringLiteral("uQword"));

    QTextDocument doc;
    // Sizes in points come out right on the sheet only when the layout knows the device.
    doc.documentLayout()->setPaintDevice(&pdf);
    QFont font = QGuiApplication::font();
    font.setPointSizeF(11);
    if (kind == QLatin1String("plain"))
        font.setFamily(QStringLiteral("monospace"));
    doc.setDefaultFont(font);
    if (kind == QLatin1String("markdown"))
        doc.setMarkdown(text);
    else if (kind == QLatin1String("rich"))
        doc.setHtml(text);
    else
        doc.setPlainText(text);

    QFont small = font;
    small.setPointSizeF(8);
    const QRect sheet(QPoint(0, 0), choice.layout.paintRectPixels(kDpi).size());
    const int foot = QFontMetrics(small, &pdf).height() * 2;
    const QSizeF body(sheet.width(), sheet.height() - foot);
    if (body.width() < 100 || body.height() < 100) {
        *error = QStringLiteral("The margins leave no room on this paper");
        return QString();
    }
    doc.setPageSize(body);
    const int count = qMax(1, doc.pageCount());
    const QList<int> pages = choice.pages(count);
    if (pages.isEmpty()) {
        *error = QStringLiteral("The document has none of the pages asked for (it has %1)").arg(count);
        return QString();
    }
    QPainter p;
    if (!p.begin(&pdf)) {
        *error = QStringLiteral("No room to make the pages ready");
        return QString();
    }
    bool first = true;
    for (const int n : pages) {
        if (!first)
            pdf.newPage();
        first = false;
        p.save();
        p.translate(0, -n * body.height());
        doc.drawContents(&p, QRectF(0, n * body.height(), body.width(), body.height()));
        p.restore();
        p.setFont(small);
        p.setPen(QColor(110, 110, 110));
        p.drawText(QRectF(0, body.height(), sheet.width(), foot), Qt::AlignHCenter | Qt::AlignBottom,
                   QStringLiteral("%1  ·  %2 / %3").arg(title).arg(n + 1).arg(count));
    }
    p.end();
    return outPath;
}

PrintJob::PrintJob(QObject *parent) : QObject(parent)
{
    connect(&m_portal, &PortalPrint::busyChanged, this, &PrintJob::busyChanged);
    connect(&m_portal, &PortalPrint::done, this, &PrintJob::done);
}

bool PrintJob::print(const QString &text, const QString &kind, const QString &title)
{
    return m_portal.start(title, [text, kind, title](const uqprint::Choice &c, QString *error, bool *) {
        const QString out = tempPdf();
        if (out.isEmpty()) {
            *error = QStringLiteral("No room to make the pages ready");
            return QString();
        }
        return textPdf(text, kind, title, c, out, error);
    });
}

} // namespace uqword
