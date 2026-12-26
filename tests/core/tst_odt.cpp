// Rich text documents: what uQword writes as .odt reads back with its formatting.
#include "odt.h"

#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTest>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QtCore/private/qzipwriter_p.h>

class TstOdt : public QObject {
    Q_OBJECT
private slots:
    void roundTrip()
    {
        QTemporaryDir dir;
        QTextDocument doc;
        QTextCursor c(&doc);
        QTextBlockFormat h;
        h.setHeadingLevel(1);
        h.setAlignment(Qt::AlignHCenter);
        c.setBlockFormat(h);
        QTextCharFormat big;
        big.setFontPointSize(20);
        big.setFontWeight(QFont::Bold);
        c.insertText(QStringLiteral("Report & notes"), big);
        c.insertBlock(QTextBlockFormat(), QTextCharFormat());
        c.insertText(QStringLiteral("Plain, "));
        QTextCharFormat it;
        it.setFontItalic(true);
        it.setFontUnderline(true);
        it.setForeground(QColor(0xc0, 0x39, 0x2b));
        c.insertText(QStringLiteral("styled"), it);
        c.insertBlock(QTextBlockFormat(), QTextCharFormat());
        QTextListFormat lf;
        lf.setStyle(QTextListFormat::ListDecimal);
        c.createList(lf);
        c.insertText(QStringLiteral("first item"));

        const QString path = dir.filePath(QStringLiteral("r.odt"));
        QCOMPARE(uqword::writeRich(path, &doc), QString());
        QVERIFY(uqword::isRichPath(path));
        QString error;
        const QString html = uqword::readOdt(path, &error);
        QCOMPARE(error, QString());
        QTextDocument back;
        back.setHtml(html);
        QCOMPARE(back.toPlainText(), QStringLiteral("Report & notes\nPlain, styled\nfirst item"));
        QTextCursor r(&back);
        r.setPosition(2);
        QVERIFY(r.charFormat().fontWeight() >= QFont::Bold);
        QCOMPARE(r.blockFormat().alignment() & Qt::AlignHorizontal_Mask, Qt::AlignHCenter);
        r.setPosition(back.toPlainText().indexOf(QStringLiteral("styled")) + 2);
        QVERIFY(r.charFormat().fontItalic());
        QVERIFY(r.charFormat().fontUnderline());
        QCOMPARE(r.charFormat().foreground().color(), QColor(0xc0, 0x39, 0x2b));
        r.setPosition(back.toPlainText().indexOf(QStringLiteral("first")));
        QVERIFY(r.currentList());
        QCOMPARE(r.currentList()->format().style(), QTextListFormat::ListDecimal);
    }

    // Laid out the way LibreOffice writes it: named styles in styles.xml, automatic ones in
    // content.xml, spaces as text:s.
    void libreOfficeShape()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("lo.odt"));
        {
            QZipWriter z(path);
            const QByteArray ns = "xmlns:office=\"urn:oasis:names:tc:opendocument:xmlns:office:1.0\" "
                "xmlns:style=\"urn:oasis:names:tc:opendocument:xmlns:style:1.0\" "
                "xmlns:text=\"urn:oasis:names:tc:opendocument:xmlns:text:1.0\" "
                "xmlns:fo=\"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0\"";
            z.addFile(QStringLiteral("styles.xml"), "<office:document-styles " + ns + "><office:styles>"
                "<style:style style:name=\"Heading_20_1\" style:family=\"paragraph\">"
                "<style:text-properties fo:font-size=\"18pt\" fo:font-weight=\"bold\"/></style:style>"
                "</office:styles></office:document-styles>");
            z.addFile(QStringLiteral("content.xml"), "<office:document-content " + ns + "><office:automatic-styles>"
                "<style:style style:name=\"T1\" style:family=\"text\"><style:text-properties fo:font-style=\"italic\" "
                "style:text-line-through-style=\"solid\"/></style:style>"
                "<style:style style:name=\"P1\" style:family=\"paragraph\"><style:paragraph-properties fo:text-align=\"end\"/></style:style>"
                "</office:automatic-styles><office:body><office:text>"
                "<text:h text:style-name=\"Heading_20_1\" text:outline-level=\"1\">Title</text:h>"
                "<text:p text:style-name=\"P1\">a<text:s text:c=\"2\"/><text:span text:style-name=\"T1\">b</text:span></text:p>"
                "</office:text></office:body></office:document-content>");
        }
        QString error;
        QTextDocument back;
        back.setHtml(uqword::readOdt(path, &error));
        QCOMPARE(error, QString());
        QCOMPARE(back.toPlainText(), QStringLiteral("Title\na  b"));
        QTextCursor r(&back);
        r.setPosition(1);
        QVERIFY(r.charFormat().fontWeight() >= QFont::Bold);
        QCOMPARE(r.charFormat().fontPointSize(), 18.0);
        r.setPosition(back.toPlainText().size());
        QVERIFY(r.charFormat().fontItalic());
        QVERIFY(r.charFormat().fontStrikeOut());
        QCOMPARE(r.blockFormat().alignment() & Qt::AlignHorizontal_Mask, Qt::AlignRight);
    }

    // What a save from here would remove is named; a file uQword wrote has none of it.
    void namesWhatASaveWouldRemove()
    {
        QTemporaryDir dir;
        QTextDocument doc;
        doc.setHtml(QStringLiteral("<h1>Title</h1><p>text</p><ul><li>one</li></ul>"));
        const QString own = dir.filePath(QStringLiteral("own.odt"));
        QCOMPARE(uqword::writeRich(own, &doc), QString());
        QCOMPARE(uqword::odtLosses(own), QStringList());

        const QByteArray ns = "xmlns:office=\"urn:oasis:names:tc:opendocument:xmlns:office:1.0\" "
            "xmlns:style=\"urn:oasis:names:tc:opendocument:xmlns:style:1.0\" "
            "xmlns:text=\"urn:oasis:names:tc:opendocument:xmlns:text:1.0\" "
            "xmlns:draw=\"urn:oasis:names:tc:opendocument:xmlns:drawing:1.0\" "
            "xmlns:xlink=\"http://www.w3.org/1999/xlink\"";
        const auto write = [&](const QString &name, const QByteArray &body, const QByteArray &master) {
            const QString path = dir.filePath(name);
            QZipWriter z(path);
            z.addFile(QStringLiteral("styles.xml"), "<office:document-styles " + ns + "><office:master-styles>"
                "<style:master-page style:name=\"Standard\">" + master + "</style:master-page>"
                "</office:master-styles></office:document-styles>");
            z.addFile(QStringLiteral("content.xml"), "<office:document-content " + ns + "><office:body><office:text>"
                + body + "</office:text></office:body></office:document-content>");
            z.close();
            return path;
        };
        // Plain text with an empty header (LibreOffice writes one for some templates): nothing.
        QCOMPARE(uqword::odtLosses(write(QStringLiteral("plain.odt"), "<text:p>hello</text:p>",
                                         "<style:header><text:p/></style:header>")), QStringList());
        const QString full = write(QStringLiteral("full.odt"),
            "<text:tracked-changes><text:changed-region/></text:tracked-changes>"
            "<text:p>a<draw:frame><draw:image xlink:href=\"Pictures/1.png\"/></draw:frame>"
            "<text:note text:note-class=\"footnote\"><text:note-citation>1</text:note-citation>"
            "<text:note-body><text:p>see</text:p></text:note-body></text:note>"
            "<office:annotation><text:p>why?</text:p></office:annotation>"
            "<draw:custom-shape/></text:p>",
            "<style:footer><text:p>Page <text:page-number/></text:p></style:footer>");
        QCOMPARE(uqword::odtLosses(full), (QStringList{QStringLiteral("pictures"), QStringLiteral("drawings"),
            QStringLiteral("footnotes"), QStringLiteral("comments"), QStringLiteral("changes"),
            QStringLiteral("headers")}));
        QCOMPARE(uqword::odtLosses(dir.filePath(QStringLiteral("missing.odt"))), QStringList());
    }

    void notAnOdt()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("x.odt"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("plain text, not a zip");
        f.close();
        QString error;
        QCOMPARE(uqword::readOdt(path, &error), QString());
        QVERIFY(!error.isEmpty());
    }
};

QTEST_MAIN(TstOdt)
#include "tst_odt.moc"
