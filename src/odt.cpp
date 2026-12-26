#include "odt.h"

#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSaveFile>
#include <QSet>
#include <QTextDocument>
#include <QTextDocumentWriter>
#include <QXmlStreamReader>
#include <QtCore/private/qzipreader_p.h>

namespace uqword {

bool isRichPath(const QString &path)
{
    return path.endsWith(QLatin1String(".odt"), Qt::CaseInsensitive);
}

namespace {

/// One named style: its CSS, its parent's name, and for list styles whether they number.
struct Style {
    QString css, parent;
    bool numbered = false;
};
using Styles = QHash<QString, Style>;

QString cssOf(const QXmlStreamAttributes &a)
{
    QString css;
    const auto add = [&css](const QString &k, const QString &v) {
        if (!v.isEmpty())
            css += k + u':' + v + u';';
    };
    const auto v = [&a](const char *ns, const char *name) {
        return a.value(QLatin1String(ns), QLatin1String(name)).toString();
    };
    static const char *fo = "urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0";
    static const char *st = "urn:oasis:names:tc:opendocument:xmlns:style:1.0";
    add(QStringLiteral("font-weight"), v(fo, "font-weight"));
    add(QStringLiteral("font-style"), v(fo, "font-style"));
    add(QStringLiteral("font-size"), v(fo, "font-size"));
    add(QStringLiteral("color"), v(fo, "color"));
    const QString bg = v(fo, "background-color");
    if (bg != QLatin1String("transparent"))
        add(QStringLiteral("background-color"), bg);
    QString family = v(fo, "font-family");
    if (family.isEmpty())
        family = v(st, "font-name");
    if (!family.isEmpty())
        add(QStringLiteral("font-family"), u'\'' + QString(family).remove(u'\'') + u'\'');
    QString deco;
    const QString under = v(st, "text-underline-style"), strike = v(st, "text-line-through-style");
    if (!under.isEmpty() && under != QLatin1String("none"))
        deco += QStringLiteral(" underline");
    if (!strike.isEmpty() && strike != QLatin1String("none"))
        deco += QStringLiteral(" line-through");
    add(QStringLiteral("text-decoration"), deco.trimmed());
    QString align = v(fo, "text-align");
    if (align == QLatin1String("start"))
        align = QStringLiteral("left");
    else if (align == QLatin1String("end"))
        align = QStringLiteral("right");
    add(QStringLiteral("text-align"), align);
    add(QStringLiteral("margin-left"), v(fo, "margin-left"));
    return css;
}

/// The styles in an office:styles or office:automatic-styles part of `xml`.
void readStyles(const QByteArray &xml, Styles &out)
{
    QXmlStreamReader r(xml);
    QString current;
    while (!r.atEnd()) {
        if (r.readNext() != QXmlStreamReader::StartElement)
            continue;
        const QStringView n = r.name();
        const auto a = r.attributes();
        if (n == QLatin1String("style") || n == QLatin1String("list-style")) {
            current = a.value(QLatin1String("style:name")).toString();
            if (current.isEmpty()) {
                for (const auto &x : a)
                    if (x.name() == QLatin1String("name"))
                        current = x.value().toString();
            }
            for (const auto &x : a)
                if (x.name() == QLatin1String("parent-style-name"))
                    out[current].parent = x.value().toString();
            out[current];
        } else if (!current.isEmpty() && (n == QLatin1String("text-properties")
                                          || n == QLatin1String("paragraph-properties"))) {
            out[current].css += cssOf(a);
        } else if (!current.isEmpty() && n == QLatin1String("list-level-style-number")) {
            out[current].numbered = true;
        }
    }
}

QString resolved(const Styles &styles, const QString &name, int depth = 0)
{
    const auto it = styles.constFind(name);
    if (it == styles.constEnd() || depth > 10)
        return {};
    return resolved(styles, it->parent, depth + 1) + it->css;
}

QString attr(const QXmlStreamAttributes &a, const char *name)
{
    for (const auto &x : a)
        if (x.name() == QLatin1String(name))
            return x.value().toString();
    return {};
}

QString styled(const char *tag, const QString &css)
{
    return css.isEmpty() ? QStringLiteral("<%1>").arg(QLatin1String(tag))
                         : QStringLiteral("<%1 style=\"%2\">").arg(QLatin1String(tag), css.toHtmlEscaped());
}

/// The body of content.xml as HTML.
QString bodyHtml(const QByteArray &xml, const Styles &styles)
{
    QXmlStreamReader r(xml);
    QString html;
    QStringList closing;   // what each open element closes with ("" for ones we skip)
    bool inBody = false;
    int inPara = 0;        // inside a paragraph or heading, where spaces between pieces count
    while (!r.atEnd()) {
        const auto t = r.readNext();
        if (t == QXmlStreamReader::StartElement) {
            const QStringView n = r.name();
            const auto a = r.attributes();
            const QString css = resolved(styles, attr(a, "style-name"));
            QString open, close;
            if (n == QLatin1String("text") && r.namespaceUri().endsWith(QLatin1String("office:1.0"))) {
                inBody = true;
            } else if (!inBody) {
            } else if (n == QLatin1String("h")) {
                ++inPara;
                const int level = qBound(1, attr(a, "outline-level").toInt(), 6);
                open = styled(qPrintable(QStringLiteral("h%1").arg(level)), css);
                close = QStringLiteral("</h%1>").arg(level);
            } else if (n == QLatin1String("p")) {
                ++inPara;
                open = styled("p", css);
                close = QStringLiteral("</p>");
            } else if (n == QLatin1String("span")) {
                open = styled("span", css);
                close = QStringLiteral("</span>");
            } else if (n == QLatin1String("list")) {
                const bool numbered = styles.value(attr(a, "style-name")).numbered;
                open = numbered ? QStringLiteral("<ol>") : QStringLiteral("<ul>");
                close = numbered ? QStringLiteral("</ol>") : QStringLiteral("</ul>");
            } else if (n == QLatin1String("list-item")) {
                open = QStringLiteral("<li>");
                close = QStringLiteral("</li>");
            } else if (n == QLatin1String("a")) {
                open = QStringLiteral("<a href=\"%1\">").arg(attr(a, "href").toHtmlEscaped());
                close = QStringLiteral("</a>");
            } else if (n == QLatin1String("table")) {
                open = QStringLiteral("<table border=\"1\" cellpadding=\"4\" cellspacing=\"0\">");
                close = QStringLiteral("</table>");
            } else if (n == QLatin1String("table-row")) {
                open = QStringLiteral("<tr>");
                close = QStringLiteral("</tr>");
            } else if (n == QLatin1String("table-cell")) {
                open = QStringLiteral("<td>");
                close = QStringLiteral("</td>");
            } else if (n == QLatin1String("s")) {
                html += QStringLiteral("&nbsp;").repeated(qBound(1, attr(a, "c").toInt(), 1000));
            } else if (n == QLatin1String("tab")) {
                html += u'\t';
            } else if (n == QLatin1String("line-break")) {
                html += QStringLiteral("<br/>");
            }
            html += open;
            closing.append(close);
        } else if (t == QXmlStreamReader::EndElement) {
            if (r.name() == QLatin1String("p") || r.name() == QLatin1String("h"))
                inPara = qMax(0, inPara - 1);
            if (!closing.isEmpty())
                html += closing.takeLast();
        } else if (t == QXmlStreamReader::Characters && inBody && (inPara > 0 || !r.isWhitespace())) {
            html += r.text().toString().toHtmlEscaped();
        }
    }
    return html;
}

} // namespace

QString readOdt(const QString &path, QString *error)
{
    QZipReader zip(path);
    if (!zip.isReadable() || zip.status() != QZipReader::NoError) {
        *error = QStringLiteral("can't read %1 as an OpenDocument file").arg(QFileInfo(path).fileName());
        return {};
    }
    const QByteArray content = zip.fileData(QStringLiteral("content.xml"));
    if (content.isEmpty()) {
        *error = QStringLiteral("%1 has no text in it (no content.xml)").arg(QFileInfo(path).fileName());
        return {};
    }
    Styles styles;
    readStyles(zip.fileData(QStringLiteral("styles.xml")), styles);
    readStyles(content, styles);
    return QStringLiteral("<html><body>") + bodyHtml(content, styles) + QStringLiteral("</body></html>");
}

QStringList odtLosses(const QString &path)
{
    QZipReader zip(path);
    if (!zip.isReadable() || zip.status() != QZipReader::NoError)
        return {};
    static const char *text = "urn:oasis:names:tc:opendocument:xmlns:text:1.0";
    static const char *draw = "urn:oasis:names:tc:opendocument:xmlns:drawing:1.0";
    static const char *office = "urn:oasis:names:tc:opendocument:xmlns:office:1.0";
    static const char *style = "urn:oasis:names:tc:opendocument:xmlns:style:1.0";
    // Shapes, and charts or formulas from another program.
    static const QSet<QString> shapes{QStringLiteral("custom-shape"), QStringLiteral("line"),
        QStringLiteral("rect"), QStringLiteral("ellipse"), QStringLiteral("circle"), QStringLiteral("polyline"),
        QStringLiteral("polygon"), QStringLiteral("path"), QStringLiteral("connector"), QStringLiteral("g"),
        QStringLiteral("object"), QStringLiteral("object-ole")};
    QSet<QString> found;
    int inHeader = 0;   // inside a page header or footer of styles.xml
    for (const char *part : {"content.xml", "styles.xml"}) {
        QXmlStreamReader r(zip.fileData(QLatin1String(part)));
        while (!r.atEnd()) {
            const auto t = r.readNext();
            const QStringView n = r.name(), ns = r.namespaceUri();
            const bool header = ns == QLatin1String(style)
                    && (n.startsWith(QLatin1String("header")) || n.startsWith(QLatin1String("footer")))
                    && n != QLatin1String("header-style") && n != QLatin1String("footer-style")
                    && n != QLatin1String("header-footer-properties");
            if (t == QXmlStreamReader::EndElement && header)
                inHeader = qMax(0, inHeader - 1);
            if (t == QXmlStreamReader::Characters && inHeader > 0 && !r.isWhitespace())
                found.insert(QStringLiteral("headers"));
            if (t != QXmlStreamReader::StartElement)
                continue;
            if (header)
                ++inHeader;
            else if (inHeader > 0 && ns == QLatin1String(text) && n != QLatin1String("p")
                     && n != QLatin1String("span"))
                found.insert(QStringLiteral("headers"));   // a page number or another field
            if (ns == QLatin1String(draw) && n == QLatin1String("image"))
                found.insert(QStringLiteral("pictures"));
            else if (ns == QLatin1String(draw) && shapes.contains(n.toString()))
                found.insert(QStringLiteral("drawings"));
            else if (ns == QLatin1String(text) && n == QLatin1String("note"))
                found.insert(QStringLiteral("footnotes"));
            else if (ns == QLatin1String(office) && n == QLatin1String("annotation"))
                found.insert(QStringLiteral("comments"));
            else if (ns == QLatin1String(text) && n == QLatin1String("changed-region"))
                found.insert(QStringLiteral("changes"));
        }
    }
    QStringList out;
    for (const char *k : {"pictures", "drawings", "footnotes", "comments", "changes", "headers"})
        if (found.contains(QLatin1String(k)))
            out.append(QLatin1String(k));
    return out;
}

QString writeRich(const QString &path, QTextDocument *doc)
{
    if (!doc)
        return QStringLiteral("nothing to save");
    if (path.endsWith(QLatin1String(".html"), Qt::CaseInsensitive)
            || path.endsWith(QLatin1String(".htm"), Qt::CaseInsensitive)) {
        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly))
            return f.errorString();
        f.write(doc->toHtml().toUtf8());
        return f.commit() ? QString() : f.errorString();
    }
    // Written beside the file first, so a failed save leaves the old file whole.
    const QString tmp = path + QStringLiteral(".uqword-new");
    QTextDocumentWriter w(tmp, "odf");
    if (!w.write(doc)) {
        QFile::remove(tmp);
        return QStringLiteral("can't write %1").arg(QFileInfo(path).fileName());
    }
    QFile::remove(path);
    if (!QFile::rename(tmp, path)) {
        QFile::remove(tmp);
        return QStringLiteral("can't replace %1").arg(QFileInfo(path).fileName());
    }
    return {};
}

} // namespace uqword
