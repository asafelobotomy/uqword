#include "cli.h"
#include "config.h"
#include "defaultapp.h"
#include "notes.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace uqword {

static const char *kUsage =
    "uqword " UQWORD_VERSION " - uQ's text editor\n"
    "\n"
    "Usage:\n"
    "  uqword [--line N] [FILE]...     open files (a missing one is created when saved)\n"
    "  uqword --new-window [FILE]...   in a new window, not the open one\n"
    "  uqword --new-note [TITLE]       a new note in the notes folder, opened\n"
    "  uqword --wait FILE...           return once the files are closed (git's or a\n"
    "                                  terminal's editor: EDITOR=\"uqword --wait\")\n"
    "  uqword config show [--json]     every setting with its value and default\n"
    "  uqword config set KEY VALUE     change one setting\n"
    "  uqword config reset KEY         back to the default\n"
    "  uqword default status [--json]  is uQword the default for text and code files?\n"
    "  uqword default set              make it the default for them\n"
    "  uqword notes [--json] [WORDS]   the notes in the notes folder, newest first\n"
    "  uqword --version | --help\n";

bool isCliCommand(const QStringList &argsIn)
{
    QStringList args = argsIn;
    args.removeAll(QStringLiteral("--json"));
    if (args.isEmpty())
        return false;
    static const QStringList cmds = {"config", "default", "notes", "--version", "-V", "--help", "-h"};
    return cmds.contains(args.first());
}

static void json(QTextStream &out, const QJsonObject &o)
{
    out << QJsonDocument(o).toJson(QJsonDocument::Compact) << '\n';
}

static int fail(QTextStream &err, const QString &msg, int code = 1)
{
    err << "uqword: " << msg << '\n';
    return code;
}

static int config(const QStringList &args, bool asJson, QTextStream &out, QTextStream &err)
{
    Config cfg;
    const QString sub = args.value(1);
    if (sub == "show" && args.size() == 2) {
        if (asJson) {
            json(out, cfg.describe());
        } else {
            for (const Key &k : keys())
                out << k.name << " = " << cfg.value(k.name).toString() << '\n';
        }
        return 0;
    }
    if (sub == "set" && args.size() == 4) {
        const QString e = cfg.set(args.at(2), args.at(3));
        if (!e.isEmpty())
            return fail(err, e, 2);
        out << args.at(2) << " = " << cfg.value(args.at(2)).toString() << '\n';
        return 0;
    }
    if (sub == "reset" && args.size() == 3) {
        const QString e = cfg.reset(args.at(2));
        if (!e.isEmpty())
            return fail(err, e, 2);
        out << args.at(2) << " = " << cfg.value(args.at(2)).toString() << " (default)\n";
        return 0;
    }
    return fail(err, "usage: uqword config show|set KEY VALUE|reset KEY", 2);
}

static int defaults(const QStringList &args, bool asJson, QTextStream &out, QTextStream &err)
{
    const QString sub = args.value(1);
    if (sub == "status" && args.size() == 2) {
        const QJsonObject s = defaultStatus();
        if (asJson) {
            json(out, s);
        } else {
            out << (s.value("default").toBool() ? "uQword is the default text editor\n"
                                                : "uQword is not the default for every type\n");
            const auto show = [](const QJsonValue &v) {
                return v.toString().isEmpty() ? QStringLiteral("none") : v.toString();
            };
            out << "text: " << show(s.value("text")) << "\nmarkdown: " << show(s.value("markdown")) << '\n';
        }
        return 0;
    }
    if (sub == "set" && args.size() == 2) {
        const QString e = makeDefault();
        if (!e.isEmpty())
            return fail(err, e);
        if (asJson)
            json(out, defaultStatus());
        else
            out << "uQword is now the default for text, code and Markdown files\n";
        return 0;
    }
    return fail(err, "usage: uqword default status|set", 2);
}

int runCli(const QStringList &argsIn, QTextStream &out, QTextStream &err)
{
    QStringList args = argsIn;
    const bool asJson = args.removeAll("--json") > 0;
    const QString cmd = args.value(0);

    if (cmd == "--version" || cmd == "-V") {
        out << "uqword " << UQWORD_VERSION << '\n';
        return 0;
    }
    if (cmd == "--help" || cmd == "-h") {
        out << kUsage;
        return 0;
    }
    if (cmd == "config")
        return config(args, asJson, out, err);
    if (cmd == "default")
        return defaults(args, asJson, out, err);
    if (cmd == "notes") {
        Config cfg;
        const QString folder = cfg.text("notes");
        const QJsonArray notes = searchNotes(folder, args.mid(1).join(u' '));
        if (asJson) {
            json(out, {{"folder", folder}, {"path", expandHome(folder)}, {"notes", notes}});
        } else {
            for (const auto &v : notes)
                out << v.toObject().value("title").toString() << "  (" << v.toObject().value("name").toString() << ")\n";
        }
        return 0;
    }
    return fail(err, "unknown command; see uqword --help", 2);
}

} // namespace uqword
