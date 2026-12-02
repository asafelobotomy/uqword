#include "editorhelper.h"
#include "app.h"
#include "syntaxtheme.h"
#include "textops.h"

#include <KSyntaxHighlighting/Definition>
#include <KSyntaxHighlighting/SyntaxHighlighter>
#include <KSyntaxHighlighting/Theme>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextOption>

namespace uqword {

static FindOptions optionsFrom(const QVariantMap &m)
{
    FindOptions o;
    o.caseSensitive = m.value(QStringLiteral("caseSensitive")).toBool();
    o.wholeWord = m.value(QStringLiteral("wholeWord")).toBool();
    o.regex = m.value(QStringLiteral("regex")).toBool();
    return o;
}

EditorHelper::EditorHelper(QObject *parent) : QObject(parent)
{
    if (App *app = App::instance())
        connect(app, &App::syntaxReloaded, this, &EditorHelper::applyDefinition);
}

EditorHelper::~EditorHelper() = default;

static QTextDocument *docOf(const QPointer<QQuickTextDocument> &d)
{
    return d ? d->textDocument() : nullptr;
}

void EditorHelper::setDocument(QQuickTextDocument *d)
{
    if (d == m_document)
        return;
    if (QTextDocument *old = docOf(m_document))
        disconnect(old, nullptr, this, nullptr);
    delete m_highlighter;
    m_highlighter = nullptr;
    m_document = d;
    if (QTextDocument *doc = docOf(m_document)) {
        m_highlighter = new KSyntaxHighlighting::SyntaxHighlighter(m_syntax ? doc : nullptr);
        connect(doc, &QTextDocument::blockCountChanged, this, [this](int n) {
            if (n != m_lastLineCount) {
                m_lastLineCount = n;
                emit lineCountChanged();
            }
        });
        m_lastLineCount = doc->blockCount();
    }
    applyDefinition();
    emit documentChanged();
    emit lineCountChanged();
}

void EditorHelper::setSyntax(bool on)
{
    if (on == m_syntax)
        return;
    m_syntax = on;
    if (m_highlighter)
        m_highlighter->setDocument(on ? docOf(m_document) : nullptr);
    applyDefinition();
    emit syntaxChanged();
}

void EditorHelper::setLanguage(const QString &name)
{
    if (name == m_language)
        return;
    m_language = name;
    applyDefinition();
    emit languageChanged();
}

void EditorHelper::applyDefinition()
{
    App *app = App::instance();
    if (!m_highlighter || !app)
        return;
    auto &repo = app->repository();
    m_highlighter->setTheme(repo.theme(QString::fromLatin1(kSyntaxThemeName)));
    // No definition (plain text) still runs the highlighter, as "None": no colours.
    m_highlighter->setDefinition(m_language.isEmpty() ? KSyntaxHighlighting::Definition()
                                                      : repo.definitionForName(m_language));
    m_highlighter->rehighlight();
}

void EditorHelper::rehighlight()
{
    if (m_highlighter)
        m_highlighter->rehighlight();
}

int EditorHelper::lineCount() const
{
    QTextDocument *doc = docOf(m_document);
    return doc ? doc->blockCount() : 0;
}

void EditorHelper::replaceRange(int start, int end, const QString &text)
{
    QTextDocument *doc = docOf(m_document);
    if (!doc)
        return;
    const int max = doc->characterCount() - 1;
    QTextCursor c(doc);
    c.setPosition(qBound(0, start, max));
    c.setPosition(qBound(0, end, max), QTextCursor::KeepAnchor);
    c.beginEditBlock();
    c.insertText(text);
    c.endEditBlock();
}

QVariantList EditorHelper::findAll(const QString &query, const QVariantMap &opts) const
{
    QVariantList out;
    QTextDocument *doc = docOf(m_document);
    if (!doc)
        return out;
    for (const Match &m : uqword::findAll(doc->toPlainText(), query, optionsFrom(opts))) {
        out.append(int(m.start));
        out.append(int(m.length));
    }
    return out;
}

QVariantMap EditorHelper::findNext(const QString &query, const QVariantMap &opts, int from,
                                   bool backward) const
{
    QTextDocument *doc = docOf(m_document);
    if (!doc)
        return {{"start", -1}};
    const QString text = doc->toPlainText();
    const QList<Match> all = uqword::findAll(text, query, optionsFrom(opts));
    const Match m = uqword::findNext(text, query, optionsFrom(opts), from, backward);
    if (m.start < 0)
        return {{"start", -1}, {"count", 0}};
    return {{"start", int(m.start)}, {"end", int(m.start + m.length)},
            {"index", int(all.indexOf(m)) + 1}, {"count", int(all.size())}};
}

int EditorHelper::replaceOne(const QString &query, const QString &replacement,
                             const QVariantMap &opts, int start, int end)
{
    QTextDocument *doc = docOf(m_document);
    if (!doc || end <= start)
        return -1;
    const FindOptions o = optionsFrom(opts);
    const QString selected = doc->toPlainText().mid(start, end - start);
    const QRegularExpression re = patternFor(query, o);
    const QString anchored = QStringLiteral("\\A(?:%1)\\z").arg(re.pattern());
    const auto m = QRegularExpression(anchored, re.patternOptions()).match(selected);
    if (!re.isValid() || !m.hasMatch())
        return -1;
    const QString with = expandReplacement(m, replacement, o.regex);
    replaceRange(start, end, with);
    return start + int(with.size());
}

int EditorHelper::replaceAll(const QString &query, const QString &replacement, const QVariantMap &opts)
{
    QTextDocument *doc = docOf(m_document);
    if (!doc)
        return 0;
    const FindOptions o = optionsFrom(opts);
    const QString text = doc->toPlainText();
    const QRegularExpression re = patternFor(query, o);
    if (!re.isValid() || query.isEmpty())
        return 0;
    QList<QRegularExpressionMatch> matches;
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        const auto m = it.next();
        if (m.capturedLength() > 0)
            matches.append(m);
    }
    if (matches.isEmpty())
        return 0;
    // From the end, so earlier positions stay right; one edit block, one undo.
    QTextCursor c(doc);
    c.beginEditBlock();
    for (qsizetype i = matches.size() - 1; i >= 0; --i) {
        const auto &m = matches.at(i);
        c.setPosition(int(m.capturedStart()));
        c.setPosition(int(m.capturedEnd()), QTextCursor::KeepAnchor);
        c.insertText(expandReplacement(m, replacement, o.regex));
    }
    c.endEditBlock();
    return int(matches.size());
}

QString EditorHelper::queryError(const QString &query, const QVariantMap &opts) const
{
    QString e;
    patternFor(query, optionsFrom(opts), &e);
    return e;
}

int EditorHelper::lineOf(int position) const
{
    QTextDocument *doc = docOf(m_document);
    return doc ? doc->findBlock(position).blockNumber() : 0;
}

int EditorHelper::columnOf(int position) const
{
    QTextDocument *doc = docOf(m_document);
    return doc ? position - doc->findBlock(position).position() : 0;
}

int EditorHelper::positionOfLine(int line) const
{
    QTextDocument *doc = docOf(m_document);
    if (!doc)
        return 0;
    const QTextBlock b = doc->findBlockByNumber(qBound(0, line, doc->blockCount() - 1));
    return b.position();
}

QVariantMap EditorHelper::linesAround(int start, int end) const
{
    QTextDocument *doc = docOf(m_document);
    if (!doc)
        return {};
    const QTextBlock first = doc->findBlock(qMin(start, end));
    QTextBlock last = doc->findBlock(qMax(start, end));
    // A selection that ends at the start of a line doesn't take that line in.
    if (end > start && last.position() == end && last != first)
        last = last.previous();
    const int from = first.position();
    const int to = last.position() + last.length() - 1;
    return {{"start", from}, {"end", to}, {"text", doc->toPlainText().mid(from, to - from)}};
}

int EditorHelper::matchingBracket(int position) const
{
    QTextDocument *doc = docOf(m_document);
    if (!doc)
        return -1;
    static const QString open = QStringLiteral("([{"), close = QStringLiteral(")]}");
    for (int at : {position, position - 1}) {
        const QChar c = doc->characterAt(at);
        const qsizetype o = open.indexOf(c), k = close.indexOf(c);
        if (o < 0 && k < 0)
            continue;
        const bool forward = o >= 0;
        const QChar mine = c, other = forward ? close.at(o) : open.at(k);
        int depth = 0;
        const int n = doc->characterCount();
        for (int i = at, steps = 0; i >= 0 && i < n && steps < 200000; i += forward ? 1 : -1, ++steps) {
            const QChar x = doc->characterAt(i);
            if (x == mine)
                ++depth;
            else if (x == other && --depth == 0)
                return i;
        }
        return -1;
    }
    return -1;
}

} // namespace uqword
