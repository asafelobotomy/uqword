#include "app.h"

#include "odt.h"
#include "defaultapp.h"
#include "fileio.h"
#include "notes.h"
#include "syntaxtheme.h"
#include "uqdiag.h"

#include <KSyntaxHighlighting/Definition>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPalette>
#include <QPdfWriter>
#include <QTemporaryFile>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextDocument>
#include <QUrl>

namespace uqword {

static App *s_instance = nullptr;

App::App(const QStringList &files, int line, bool firstWindow, QObject *parent)
    : QObject(parent), m_session(firstWindow ? Session() : Session::forExtraWindow()), m_initial(files),
      m_initialLine(line)
{
    s_instance = this;
    loadSettings();
    m_configWatch.addPath(QFileInfo(m_config.path()).absolutePath());
    if (QFileInfo::exists(m_config.path()))
        m_configWatch.addPath(m_config.path());
    connect(&m_configWatch, &QFileSystemWatcher::fileChanged, this, &App::loadSettings);
    // A save that replaces the file (ours too) drops it from the watch: watch it again.
    connect(&m_fileWatch, &QFileSystemWatcher::fileChanged, this, [this](const QString &path) {
        if (QFileInfo::exists(path) && !m_fileWatch.files().contains(path))
            m_fileWatch.addPath(path);
        emit diskChanged(path);
    });
    connect(&m_configWatch, &QFileSystemWatcher::directoryChanged, this, [this] {
        if (QFileInfo::exists(m_config.path()) && !m_configWatch.files().contains(m_config.path()))
            m_configWatch.addPath(m_config.path());
        loadSettings();
    });

    // The "uQ" colour theme for code is written from the tokens and found through this path.
    m_syntaxDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                  + QStringLiteral("/uqword/syntax");
    updateSyntaxTheme();
    m_repo.addCustomSearchPath(m_syntaxDir);
    if (m_repo.definitions().isEmpty())
        qWarning("[UQWORD-003] no syntax definitions found: code shows without colours");
    connect(&m_repo, &KSyntaxHighlighting::Repository::reloaded, this, &App::syntaxReloaded);
    connect(&m_theme, &uqtheme::Watcher::tokensChanged, this, &App::updateSyntaxTheme);
    updateDefault();
}

App::~App()
{
    if (s_instance == this)
        s_instance = nullptr;
}

App *App::instance() { return s_instance; }

App *App::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

QVariantMap App::defaults() const
{
    QVariantMap d;
    for (const Key &k : keys())
        d.insert(k.name, k.fallback);
    return d;
}

void App::loadSettings()
{
    m_config.load();
    QVariantMap s;
    for (const Key &k : keys())
        s.insert(k.name, m_config.value(k.name));
    if (s != m_settings) {
        m_settings = s;
        emit settingsChanged();
    }
}

void App::updateSyntaxTheme()
{
    const Palette p = paletteFrom(m_theme.tokens());
    // Links in the Markdown preview take the app palette's link colour.
    QPalette pal = QGuiApplication::palette();
    pal.setColor(QPalette::Link, p.accent);
    pal.setColor(QPalette::LinkVisited, p.accent);
    QGuiApplication::setPalette(pal);
    if (writeSyntaxTheme(m_syntaxDir, p))
        m_repo.reload();
}

void App::updateDefault()
{
    const bool d = defaultStatus().value(QStringLiteral("default")).toBool();
    if (d != m_isDefault) {
        m_isDefault = d;
        emit defaultChanged();
    }
}

QVariantList App::languages() const
{
    QVariantList out;
    for (const auto &d : m_repo.definitions())
        if (!d.isHidden())
            out.append(QVariantMap{{"name", d.name()}, {"label", d.translatedName()},
                                   {"section", d.translatedSection()}});
    return out;
}

QString App::notesFolder() const { return m_config.text(QStringLiteral("notes")); }

QString App::toPath(const QVariant &v) const
{
    const QUrl url = v.toUrl();
    if (url.isLocalFile())
        return url.toLocalFile();
    const QString s = v.toString();
    if (s.startsWith(QLatin1String("file:")))
        return QUrl(s).toLocalFile();
    return expandHome(s);
}

QUrl App::toUrl(const QString &path) const { return QUrl::fromLocalFile(path); }
QString App::folderOf(const QString &path) const { return QFileInfo(path).absolutePath(); }
QString App::homeFolder() const { return QDir::homePath(); }
bool App::exists(const QString &path) const { return !path.isEmpty() && QFileInfo::exists(path); }

QString App::languageFor(const QString &path, const QString &firstLine) const
{
    auto d = m_repo.definitionForFileName(QFileInfo(path).fileName());
    if (!d.isValid() && firstLine.startsWith(QLatin1String("#!"))) {
        const QString interp = firstLine.section(u'/', -1).section(u' ', -1);
        static const QMap<QString, QString> shebang = {
            {"sh", "Bash"}, {"bash", "Bash"}, {"zsh", "Zsh"}, {"fish", "Fish"},
            {"python", "Python"}, {"python3", "Python"}, {"node", "JavaScript"},
            {"perl", "Perl"}, {"ruby", "Ruby"}, {"lua", "Lua"}};
        const QString base = interp.section(u' ', 0, 0);
        if (shebang.contains(base))
            d = m_repo.definitionForName(shebang.value(base));
    }
    return d.isValid() ? d.name() : QString();
}

QVariantMap App::commentMarkers(const QString &language) const
{
    const auto d = m_repo.definitionForName(language);
    if (!d.isValid())
        return {};
    const auto multi = d.multiLineCommentMarker();
    return {{"line", d.singleLineCommentMarker()}, {"start", multi.first}, {"end", multi.second}};
}

QVariantMap App::readFile(const QString &pathOrUrl, bool force)
{
    const QString path = QFileInfo(toPath(pathOrUrl)).absoluteFilePath();
    if (isRichPath(path))
        return readRich(path);
    const Loaded l = readText(path, force);
    if (!l.error.isEmpty())
        qWarning().noquote() << QStringLiteral("[UQWORD-001] %1").arg(l.error);
    return {{"path", path},
            {"name", QFileInfo(path).fileName()},
            {"text", l.text},
            {"encoding", l.encoding},
            {"eol", l.eol},
            {"readOnly", l.readOnly},
            {"binary", l.binary},
            {"error", l.error},
            {"stamp", stamp(path)},
            {"language", l.error.isEmpty() ? languageFor(path, l.text.section(u'\n', 0, 0)) : QString()}};
}

QVariantMap App::readRich(const QString &path) const
{
    QString error;
    const QString html = QFileInfo::exists(path) ? readOdt(path, &error) : QString();
    if (!error.isEmpty())
        qWarning().noquote() << QStringLiteral("[UQWORD-001] %1").arg(error);
    const QFileInfo fi(path);
    return {{"path", path}, {"name", fi.fileName()}, {"text", html}, {"rich", true},
            {"encoding", QStringLiteral("UTF-8")}, {"eol", QStringLiteral("LF")},
            {"readOnly", fi.exists() && !fi.isWritable()}, {"binary", false}, {"error", error},
            {"stamp", stamp(path)}, {"language", QString()},
            {"lost", fi.exists() ? odtLosses(path).join(u' ') : QString()}};
}

QString App::writeFile(const QString &pathOrUrl, const QString &text, const QString &encoding,
                       const QString &eol)
{
    const QString path = toPath(pathOrUrl);
    SaveOptions opt;
    opt.encoding = encoding.isEmpty() ? QStringLiteral("UTF-8") : encoding;
    opt.eol = eol.isEmpty() ? QStringLiteral("LF") : eol;
    opt.trimTrailing = m_config.boolean(QStringLiteral("trim_trailing"));
    opt.finalNewline = m_config.boolean(QStringLiteral("final_newline"));
    const QString e = writeText(path, text, opt);
    if (!e.isEmpty())
        qWarning().noquote() << QStringLiteral("[UQWORD-002] %1").arg(e);
    else
        addRecent(QFileInfo(path).absoluteFilePath());
    return e;
}

QString App::stamp(const QString &path) const
{
    const QFileInfo fi(path);
    if (!fi.exists())
        return QString();
    return QStringLiteral("%1:%2").arg(fi.lastModified().toMSecsSinceEpoch()).arg(fi.size());
}

void App::watchFiles(const QStringList &paths)
{
    const QStringList now = m_fileWatch.files();
    for (const QString &p : now)
        if (!paths.contains(p))
            m_fileWatch.removePath(p);
    for (const QString &p : paths)
        if (!p.isEmpty() && !now.contains(p) && QFileInfo::exists(p))
            m_fileWatch.addPath(p);
}

QString App::setSetting(const QString &key, const QString &value)
{
    const QString e = value.isEmpty() && findKey(key) && findKey(key)->type != QLatin1String("text")
                          ? m_config.reset(key)
                          : m_config.set(key, value);
    loadSettings();
    return e;
}

QString App::exportDocument(const QString &pathOrUrl, const QString &text, const QString &kind,
                            const QString &title)
{
    const QString path = toPath(pathOrUrl);
    QTextDocument doc;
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
    if (path.endsWith(QLatin1String(".html"), Qt::CaseInsensitive)) {
        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly))
            return f.errorString();
        f.write(doc.toHtml().toUtf8());
        return f.commit() ? QString() : f.errorString();
    }
    QPdfWriter writer(path);
    writer.setTitle(title);
    writer.setCreator(QStringLiteral("uQword"));
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(18, 18, 18, 18), QPageLayout::Millimeter);
    doc.print(&writer);
    return QFileInfo(path).size() > 0 ? QString() : QStringLiteral("can't write %1").arg(path);
}

QVariantList App::notes(const QString &query) const
{
    return searchNotes(notesFolder(), query).toVariantList();
}

QString App::newNote(const QString &title)
{
    return createNote(title);
}

QVariantMap App::loadSession() const
{
    // The first window also takes in what a crashed extra window had unsaved.
    if (!m_session.extra() && m_session.adopt() > 0)
        qInfo("uqword: brought back unsaved documents from a window that stopped unexpectedly");
    return m_session.load().toVariantMap();
}

QString App::saveSession(const QVariantList &docs, int current)
{
    return m_session.save(QJsonArray::fromVariantList(docs), current);
}

void App::addRecent(const QString &path)
{
    m_session.addRecent(path);
    emit recentChanged();
}

void App::clearRecent()
{
    m_session.clearRecent();
    emit recentChanged();
}

void App::makeDefault()
{
    const QString e = uqword::makeDefault();
    if (!e.isEmpty())
        qWarning().noquote() << QStringLiteral("[UQWORD-002] %1").arg(e);
    updateDefault();
}

QVariantMap App::takeInitial()
{
    QVariantMap out{{"files", m_initial}, {"line", m_initialLine}};
    m_initial.clear();
    m_initialLine = 0;
    return out;
}

void App::raise()
{
    if (!m_window)
        return;
    m_window->show();
    m_window->raise();
    m_window->requestActivate();
}

void App::copyText(const QString &text) const { QGuiApplication::clipboard()->setText(text); }

void App::writeFileAsAdmin(const QString &pathIn, const QString &text, const QString &encoding,
                           const QString &eol)
{
    const QString path = QFileInfo(toPath(pathIn)).absoluteFilePath();
    // The bytes are made the usual way in a private file, then `pkexec tee -- PATH` writes them
    // into the file itself, so it keeps its owner and permissions. No shell is involved.
    QTemporaryFile tmp(QDir(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)).filePath(
        QStringLiteral("uqword-admin-XXXXXX")));
    if (!tmp.open())
        return emit adminSaved(path, tmp.errorString());
    tmp.close();
    SaveOptions opt;
    opt.encoding = encoding.isEmpty() ? QStringLiteral("UTF-8") : encoding;
    opt.eol = eol.isEmpty() ? QStringLiteral("LF") : eol;
    opt.trimTrailing = m_config.boolean(QStringLiteral("trim_trailing"));
    opt.finalNewline = m_config.boolean(QStringLiteral("final_newline"));
    QString e = writeText(tmp.fileName(), text, opt);
    QFile f(tmp.fileName());
    if (e.isEmpty() && !f.open(QIODevice::ReadOnly))
        e = f.errorString();
    if (!e.isEmpty())
        return emit adminSaved(path, e);
    const QByteArray bytes = f.readAll();
    // UQWORD_PKEXEC: tests put a stand-in for pkexec here.
    const QString pkexec = qEnvironmentVariable("UQWORD_PKEXEC", QStringLiteral("/usr/bin/pkexec"));
    auto *p = new QProcess(this);
    p->setStandardOutputFile(QProcess::nullDevice());
    connect(p, &QProcess::finished, this, [this, p, path](int code, QProcess::ExitStatus st) {
        p->deleteLater();
        QString err;
        if (st != QProcess::NormalExit)
            err = QStringLiteral("the administrator save stopped");
        else if (code == 126 || code == 127)
            err = QStringLiteral("not allowed (the password wasn't given)");
        else if (code != 0)
            err = QString::fromLocal8Bit(p->readAllStandardError()).trimmed().section(u'\n', 0, 0);
        if (!err.isEmpty())
            qWarning().noquote() << QStringLiteral("[UQWORD-002] can't save %1 as administrator: %2").arg(path, err);
        emit adminSaved(path, err);
    });
    connect(p, &QProcess::errorOccurred, this, [this, p, path](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            p->deleteLater();
            emit adminSaved(path, QStringLiteral("pkexec isn't installed"));
        }
    });
    p->start(pkexec, {QStringLiteral("/usr/bin/tee"), QStringLiteral("--"), path});
    p->write(bytes);
    p->closeWriteChannel();
}

void App::closedFile(const QString &path)
{
    emit fileClosed(path);
    if (m_waitFiles.remove(path) && m_waitFiles.isEmpty() && m_window)
        m_window->close();
}

} // namespace uqword
