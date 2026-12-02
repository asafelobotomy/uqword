#include "syntaxtheme.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

namespace uqword {

static QColor tokenColor(const QVariantMap &colors, const char *key, const char *fallback)
{
    const QColor c(colors.value(QLatin1String(key)).toString());
    return c.isValid() ? c : QColor(QLatin1String(fallback));
}

Palette paletteFrom(const QVariantMap &tokens)
{
    const bool present = tokens.value(QStringLiteral("present")).toBool();
    const QVariantMap c = present ? tokens.value(QStringLiteral("colors")).toMap() : QVariantMap();
    Palette p;
    p.bg = tokenColor(c, "bg", "#1f1f22");
    p.surface = tokenColor(c, "surface", "#2b2b2e");
    p.text = tokenColor(c, "text", "#e4e4e7");
    p.muted = tokenColor(c, "text_muted", "#a9a9ac");
    p.accent = tokenColor(c, "accent", "#8ab4f8");
    p.success = tokenColor(c, "success", "#81c995");
    p.warning = tokenColor(c, "warning", "#fdd663");
    p.error = tokenColor(c, "error", "#f28b82");
    p.dark = present ? tokens.value(QStringLiteral("variant")).toString() != QLatin1String("light")
                     : p.bg.lightnessF() < 0.5;
    return p;
}

/// The accent turned round the colour wheel: extra hues that still sit with the theme.
static QColor turned(const QColor &c, int degrees)
{
    const QColor h = c.toHsl();
    const int hue = ((h.hslHue() < 0 ? 0 : h.hslHue()) + degrees + 360) % 360;
    return QColor::fromHsl(hue, h.hslSaturation(), h.lightness());
}

static QJsonObject style(const QColor &c, bool bold = false, bool italic = false)
{
    QJsonObject o{{"text-color", c.name()}, {"selected-text-color", c.name()}};
    if (bold)
        o.insert("bold", true);
    if (italic)
        o.insert("italic", true);
    return o;
}

QJsonObject syntaxTheme(const Palette &p)
{
    const QColor fn = turned(p.accent, 40);
    const QColor type = turned(p.accent, -60);
    const QColor pre = turned(p.accent, 120);
    const QColor cons = turned(p.warning, -25);
    QJsonObject alert = style(p.error, true);
    alert.insert("background-color", QColor(p.error.red(), p.error.green(), p.error.blue(), 40).name(QColor::HexArgb));
    const QJsonObject styles{
        {"Normal", style(p.text)},
        {"Keyword", style(p.accent, true)},
        {"ControlFlow", style(p.accent, true)},
        {"Function", style(fn)},
        {"Variable", style(turned(p.accent, 80))},
        {"Operator", style(p.text)},
        {"BuiltIn", style(type)},
        {"Extension", style(fn)},
        {"Preprocessor", style(pre)},
        {"Attribute", style(pre)},
        {"Import", style(pre)},
        {"Char", style(p.success)},
        {"SpecialChar", style(cons)},
        {"String", style(p.success)},
        {"VerbatimString", style(p.success)},
        {"SpecialString", style(cons)},
        {"DataType", style(type)},
        {"DecVal", style(p.warning)},
        {"BaseN", style(p.warning)},
        {"Float", style(p.warning)},
        {"Constant", style(cons)},
        {"Comment", style(p.muted, false, true)},
        {"Documentation", style(p.muted, false, true)},
        {"Annotation", style(fn)},
        {"CommentVar", style(fn, false, true)},
        {"RegionMarker", style(p.muted)},
        {"Information", style(p.accent)},
        {"Warning", style(p.warning, true)},
        {"Alert", alert},
        {"Error", style(p.error)},
        {"Others", style(fn)},
    };
    const QJsonObject editor{
        {"BackgroundColor", p.bg.name()},
        {"TextSelection", p.accent.name()},
        {"CurrentLine", p.surface.name()},
        {"LineNumbers", p.muted.name()},
        {"CurrentLineNumber", p.text.name()},
        {"SearchHighlight", p.warning.name()},
        {"BracketMatching", p.surface.name()},
    };
    return {{"metadata", QJsonObject{{"name", QString::fromLatin1(kSyntaxThemeName)}, {"revision", 1},
                                     {"license", "MIT"}}},
            {"text-styles", styles},
            {"editor-colors", editor}};
}

bool writeSyntaxTheme(const QString &dir, const Palette &p)
{
    const QString path = dir + QStringLiteral("/themes/uq.theme");
    const QByteArray data = QJsonDocument(syntaxTheme(p)).toJson();
    QFile old(path);
    if (old.open(QIODevice::ReadOnly) && old.readAll() == data)
        return false;
    QDir().mkpath(dir + QStringLiteral("/themes"));
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(data);
    return f.commit();
}

} // namespace uqword
