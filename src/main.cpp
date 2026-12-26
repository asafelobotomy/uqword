#include "uqwheel.h"
#include "app.h"
#include "cli.h"
#include "instance.h"
#include "notes.h"
#include "provider.h"
#include "uqdiag.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTextStream>
#include <QUrl>

int main(int argc, char **argv)
{
    // uQ's log format and crash records (uQ's native/uq-diag).
    uqdiag::init("uqword", UQWORD_VERSION);
    QStringList args;
    for (int i = 1; i < argc; ++i)
        args.append(QString::fromLocal8Bit(argv[i]));

    if (args.value(0) == QLatin1String("provider"))
        return uqword::runProvider(argc, argv);
    if (uqword::isCliCommand(args)) {
        QCoreApplication core(argc, argv);
        QTextStream out(stdout), err(stderr);
        return uqword::runCli(args, out, err);
    }
    // Options, then files; "--" ends options so a file may be called "config".
    bool newWindow = false, wait = false;
    int line = 0;
    QStringList files;
    bool options = true;
    for (int i = 0; i < args.size(); ++i) {
        const QString &a = args.at(i);
        if (options && a == QLatin1String("--")) {
            options = false;
        } else if (options && a == QLatin1String("--new-window")) {
            newWindow = true;
        } else if (options && (a == QLatin1String("--wait") || a == QLatin1String("-w"))) {
            wait = true;
        } else if (options && a == QLatin1String("--new-note")) {
            // A new note in the notes folder, titled by the next argument (if it isn't an option).
            const QString title = i + 1 < args.size() && !args.at(i + 1).startsWith(u'-') ? args.at(++i) : QString();
            const QString path = uqword::createNote(title);
            if (path.isEmpty())
                return 1;
            files.append(path);
        } else if (options && (a == QLatin1String("--line") || a == QLatin1String("-l")) && i + 1 < args.size()) {
            line = args.at(++i).toInt();
        } else if (options && a.startsWith(u'+') && a.mid(1).toInt() > 0) {
            line = a.mid(1).toInt();
        } else {
            files.append(a.startsWith(QLatin1String("file://")) ? QUrl(a).toLocalFile()
                                                                 : QFileInfo(a).absoluteFilePath());
        }
    }

    QGuiApplication gui(argc, argv);
    // The mouse wheel only scrolls: it never changes a drop-down box, slider or number box the
    // pointer is over (uQ's uq-wheel kit).
    uqwheel::guardQuick();
    QGuiApplication::setApplicationName(QStringLiteral("uqword"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("uQword"));
    QGuiApplication::setApplicationVersion(QStringLiteral(UQWORD_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("io.github.asafelobotomy.uqword"));
    QGuiApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("io.github.asafelobotomy.uqword"),
                                                    QIcon(QStringLiteral(":/qt/qml/Uqword/icons/uqword.svg"))));
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
        QQuickStyle::setStyle(QStringLiteral("Basic"));

    // The first window listens for later `uqword FILE` calls and owns the saved session. A
    // window beside it (--new-window, or the socket is another window's) keeps its own.
    uqword::InstanceServer server;
    bool firstWindow = false;
    if (!newWindow) {
        if (uqword::forwardToRunning(files, line, wait))
            return 0;
        firstWindow = server.listen();
    }

    uqword::App app(files, line, firstWindow);
    QObject::connect(&server, &uqword::InstanceServer::openRequested, &app, &uqword::App::openRequested);
    QObject::connect(&app, &uqword::App::fileClosed, &server, &uqword::InstanceServer::fileClosed);
    if (wait)
        app.waitFor(files);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &gui,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Uqword", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    app.setWindow(qobject_cast<QQuickWindow *>(engine.rootObjects().first()));
    return QGuiApplication::exec();
}
