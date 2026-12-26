// The glue between the window and the files: settings, reading and saving, the session, recent
// files, notes, syntax definitions and exports. QML sees it as the `App` singleton.
#pragma once

#include "config.h"
#include "session.h"
#include "theme.h"

#include <KSyntaxHighlighting/Repository>
#include <QFileSystemWatcher>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QQuickWindow>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

namespace uqword {

class App : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(uqtheme::Watcher *theme READ theme CONSTANT)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    /// Each setting's default: the settings window marks the ones that differ.
    Q_PROPERTY(QVariantMap defaults READ defaults CONSTANT)
    Q_PROPERTY(QStringList recent READ recent NOTIFY recentChanged)
    Q_PROPERTY(QVariantList languages READ languages NOTIFY syntaxReloaded)
    Q_PROPERTY(QString notesFolder READ notesFolder NOTIFY settingsChanged)
    Q_PROPERTY(bool isDefault READ isDefault NOTIFY defaultChanged)
    Q_PROPERTY(QString version READ version CONSTANT)

public:
    /// The files given on the command line and the line to go to (0: none). `firstWindow` is
    /// false for a window beside one that already runs: it keeps its documents apart (session.h).
    App(const QStringList &files, int line, bool firstWindow = true, QObject *parent = nullptr);
    ~App() override;
    static App *instance();
    static App *create(QQmlEngine *, QJSEngine *);

    uqtheme::Watcher *theme() { return &m_theme; }
    QVariantMap settings() const { return m_settings; }
    QVariantMap defaults() const;
    QStringList recent() const { return m_session.recent(); }
    QVariantList languages() const;
    QString notesFolder() const;
    bool isDefault() const { return m_isDefault; }
    QString version() const { return QStringLiteral(UQWORD_VERSION); }
    KSyntaxHighlighting::Repository &repository() { return m_repo; }
    void setWindow(QQuickWindow *w) { m_window = w; }

    /// {path, name, text, encoding, eol, readOnly, binary, error, language}.
    Q_INVOKABLE QVariantMap readFile(const QString &pathOrUrl, bool force = false);
    /// Saves with the document's encoding and line endings and the save settings. "" when saved.
    Q_INVOKABLE QString writeFile(const QString &pathOrUrl, const QString &text,
                                  const QString &encoding, const QString &eol);
    /// What the file on disk is now ("modified-ms:size"), "" when it's gone: a document keeps the
    /// one it was read or saved at, and a different one means something else changed the file.
    Q_INVOKABLE QString stamp(const QString &path) const;
    /// The open files to watch; `diskChanged` fires when one changes or goes.
    Q_INVOKABLE void watchFiles(const QStringList &paths);
    /// The syntax definition's name for a file (by name, then by its first line), "" for none.
    Q_INVOKABLE QString languageFor(const QString &path, const QString &firstLine = QString()) const;
    Q_INVOKABLE QVariantMap commentMarkers(const QString &language) const;
    Q_INVOKABLE QString setSetting(const QString &key, const QString &value);
    /// `kind`: "plain", "markdown" or "rich" (HTML from a rich text document).
    Q_INVOKABLE QString exportDocument(const QString &pathOrUrl, const QString &text,
                                       const QString &kind, const QString &title);

    Q_INVOKABLE QVariantList notes(const QString &query = QString()) const;
    /// Makes an empty note called `title` in the notes folder; its path, or "" when it can't.
    Q_INVOKABLE QString newNote(const QString &title);

    Q_INVOKABLE QVariantMap loadSession() const;
    Q_INVOKABLE QString saveSession(const QVariantList &docs, int current);
    Q_INVOKABLE void addRecent(const QString &path);
    Q_INVOKABLE void clearRecent();
    Q_INVOKABLE void makeDefault();

    Q_INVOKABLE QString toPath(const QVariant &urlOrPath) const;
    Q_INVOKABLE QUrl toUrl(const QString &path) const;
    Q_INVOKABLE QString folderOf(const QString &path) const;
    Q_INVOKABLE QString homeFolder() const;
    Q_INVOKABLE bool exists(const QString &path) const;
    /// The files given on the command line (and the line to go to), once.
    Q_INVOKABLE QVariantMap takeInitial();
    Q_INVOKABLE void raise();
    Q_INVOKABLE void copyText(const QString &text) const;
    /// Saves a file the user can't write (a system file) through pkexec, which asks for the
    /// administrator password; answers with adminSaved(path, error) when done.
    Q_INVOKABLE void writeFileAsAdmin(const QString &path, const QString &text, const QString &encoding,
                                      const QString &eol);
    /// A tab for `path` was closed (for `uqword --wait`).
    Q_INVOKABLE void closedFile(const QString &path);
    /// This window was started with --wait on these files: it closes when they are all closed.
    void waitFor(const QStringList &files) { m_waitFiles = QSet<QString>(files.begin(), files.end()); }

signals:
    void settingsChanged();
    void recentChanged();
    void defaultChanged();
    void syntaxReloaded();
    /// Another `uqword FILE` while this window runs.
    void openRequested(const QStringList &files, int line);
    void diskChanged(const QString &path);
    void fileClosed(const QString &path);
    void adminSaved(const QString &path, const QString &error);

private:
    QVariantMap readRich(const QString &path) const;
    void loadSettings();
    void updateSyntaxTheme();
    void updateDefault();
    Config m_config;
    Session m_session;
    uqtheme::Watcher m_theme{tokensPath()};
    QFileSystemWatcher m_configWatch;
    QFileSystemWatcher m_fileWatch;
    KSyntaxHighlighting::Repository m_repo;
    QString m_syntaxDir;
    QVariantMap m_settings;
    QStringList m_initial;
    QSet<QString> m_waitFiles;
    int m_initialLine = 0;
    bool m_isDefault = false;
    QPointer<QQuickWindow> m_window;
};

} // namespace uqword
