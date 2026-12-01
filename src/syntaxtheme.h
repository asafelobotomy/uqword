// A KSyntaxHighlighting colour theme made from uQ's theme tokens, so code takes the desktop's
// colours: keywords in the accent, strings in the success colour, numbers in the warning colour,
// comments muted. Without uQ the fallback palette (Theme.qml's) is used the same way.
#pragma once

#include <QColor>
#include <QJsonObject>
#include <QVariantMap>

namespace uqword {

inline constexpr auto kSyntaxThemeName = "uQ";

/// The colours the theme is made from: the token's colour, else uQ's Graphite fallback.
struct Palette {
    QColor bg, surface, text, muted, accent, success, warning, error;
    bool dark = true;
};
Palette paletteFrom(const QVariantMap &tokens);

/// The .theme file's JSON (KSyntaxHighlighting's theme format), named "uQ".
QJsonObject syntaxTheme(const Palette &p);

/// Writes it to `dir`/themes/uq.theme (dir is added to the repository's search paths).
/// Returns whether the file changed.
bool writeSyntaxTheme(const QString &dir, const Palette &p);

} // namespace uqword
