#include "config.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>

namespace uqword {

const QList<Key> &keys()
{
    static const QList<Key> all = {
        {"font_family", "text", QString(), {}, QStringLiteral("^[^\\x00-\\x1f,;]{0,80}$"),
         "Font for the text; empty means uQ's monospace font."},
        {"font_size", "text", QString(), {}, QStringLiteral("^(|[6-9]|[1-3][0-9]|4[0-8])$"),
         "Text size in points (6 to 48); empty means uQ's size."},
        {"tab_width", "choice", QStringLiteral("4"), {"2", "4", "8"}, {},
         "How many columns a tab takes."},
        {"indent", "choice", QStringLiteral("spaces"), {"spaces", "tabs"}, {},
         "What the Tab key inserts: spaces up to the tab width, or a tab."},
        {"word_wrap", "choice", QStringLiteral("auto"), {"auto", "on", "off"}, {},
         "Wrap long lines: auto wraps prose (text, Markdown) and leaves code unwrapped."},
        {"line_numbers", "bool", true, {}, {}, "Show line numbers beside the text."},
        {"highlight_line", "bool", true, {}, {}, "Shade the line the cursor is on."},
        {"show_whitespace", "bool", false, {}, {}, "Show spaces as dots, tabs as arrows and line ends as ¶."},
        {"keys", "choice", QStringLiteral("standard"), {"standard", "vim", "nano"}, {},
         "Editing keys: standard, Vim's (modes, motions, : commands) or nano's (^K cut, ^U paste, ^O save)."},
        {"auto_indent", "bool", true, {}, {}, "Start a new line at the indent of the one above."},
        {"auto_pairs", "bool", true, {}, {}, "Close brackets and quotes as you type them."},
        {"markdown_preview", "bool", true, {}, {}, "Show Markdown files formatted beside the text."},
        {"trim_trailing", "bool", false, {}, {}, "Remove spaces at the ends of lines when saving."},
        {"final_newline", "bool", true, {}, {}, "End the file with a line break when saving."},
        {"startup", "choice", QStringLiteral("previous"), {"previous", "blank"}, {},
         "On start: reopen the files and unsaved new documents you had open, or a blank page."},
        {"autosave", "choice", QStringLiteral("off"), {"off", "leave", "pause"}, {},
         "Save files by themselves: when you switch tab or window, or after a pause in typing."},
        {"notes", "text", QStringLiteral("~/Documents/Notes"), {},
         QStringLiteral("^~?/[^\\x00-\\x1f]{0,511}$"),
         "Folder the Notes panel lists and saves new notes in."},
    };
    return all;
}

const Key *findKey(const QString &name)
{
    for (const Key &k : keys())
        if (k.name == name)
            return &k;
    return nullptr;
}

static QString xdg(const char *var, const QString &fallback)
{
    const QString v = qEnvironmentVariable(var);
    return QDir::isAbsolutePath(v) ? v : QDir::homePath() + fallback;
}

QString configPath()
{
    const QString env = qEnvironmentVariable("UQWORD_CONFIG");
    if (!env.isEmpty())
        return env;
    return xdg("XDG_CONFIG_HOME", "/.config") + "/uqword/config.json";
}

Config::Config(QString path) : m_path(std::move(path)) { load(); }

QVariant Config::parse(const Key &key, const QString &raw, QString *error)
{
    const QString v = raw.trimmed();
    if (key.type == "bool") {
        static const QStringList yes = {"true", "on", "yes", "1"};
        static const QStringList no = {"false", "off", "no", "0"};
        if (yes.contains(v.toLower()))
            return true;
        if (no.contains(v.toLower()))
            return false;
        *error = QStringLiteral("%1 is on or off (true/false), not \"%2\"").arg(key.name, raw);
        return {};
    }
    if (key.type == "choice") {
        if (key.choices.contains(v))
            return v;
        *error = QStringLiteral("%1 is one of %2").arg(key.name, key.choices.join(", "));
        return {};
    }
    if (!QRegularExpression(key.pattern).match(v).hasMatch()) {
        *error = QStringLiteral("\"%1\" is not a valid %2").arg(raw, key.name);
        return {};
    }
    return v;
}

void Config::load()
{
    m_values = {};
    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > 64 * 1024)
        return;
    const QJsonObject in = QJsonDocument::fromJson(f.readAll()).object();
    for (const Key &k : keys()) {
        const QJsonValue v = in.value(k.name);
        if (v.isUndefined())
            continue;
        QString err;
        const QString raw = v.isBool() ? (v.toBool() ? "true" : "false") : v.toString();
        if (!v.isBool() && !v.isString())
            continue;
        const QVariant ok = parse(k, raw, &err);
        if (ok.isValid())
            m_values.insert(k.name, QJsonValue::fromVariant(ok));
    }
}

QVariant Config::value(const QString &key) const
{
    const Key *k = findKey(key);
    if (!k)
        return {};
    const QJsonValue v = m_values.value(key);
    return v.isUndefined() ? k->fallback : v.toVariant();
}

QString Config::save() const
{
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile f(m_path);
    if (!f.open(QIODevice::WriteOnly))
        return QStringLiteral("can't write %1: %2").arg(m_path, f.errorString());
    f.write(QJsonDocument(m_values).toJson(QJsonDocument::Indented));
    if (!f.commit())
        return QStringLiteral("can't write %1: %2").arg(m_path, f.errorString());
    return {};
}

QString Config::set(const QString &key, const QString &raw)
{
    const Key *k = findKey(key);
    if (!k)
        return QStringLiteral("unknown setting \"%1\"").arg(key);
    load();
    QString err;
    const QVariant v = parse(*k, raw, &err);
    if (!v.isValid())
        return err;
    m_values.insert(key, QJsonValue::fromVariant(v));
    return save();
}

QString Config::reset(const QString &key)
{
    if (!findKey(key))
        return QStringLiteral("unknown setting \"%1\"").arg(key);
    load();
    m_values.remove(key);
    return save();
}

QJsonObject Config::describe() const
{
    QJsonArray list;
    for (const Key &k : keys()) {
        QJsonObject o{{"key", k.name},
                      {"type", k.type},
                      {"default", QJsonValue::fromVariant(k.fallback)},
                      {"value", QJsonValue::fromVariant(value(k.name))},
                      {"set", m_values.contains(k.name)},
                      {"help", k.help}};
        if (!k.choices.isEmpty())
            o.insert("choices", QJsonArray::fromStringList(k.choices));
        list.append(o);
    }
    return {{"settings", list}, {"path", m_path}};
}

} // namespace uqword
