pragma Singleton
import QtQuick
import Uqword

// Every colour, radius, font size and speed the window uses: uQ's shared theme base
// (UqThemeBase.qml, vendored unchanged from uQ's native/uq-consts). On uQ it follows uQ's theme
// and Reduce motion live; elsewhere it is uQ's Graphite palette.
UqThemeBase {
    tokens: App.theme.tokens

    // The text: the font from the settings, else uQ's monospace font, at the set size.
    readonly property string editorFont: App.settings.font_family ? App.settings.font_family : fontMono
    readonly property real editorSize: App.settings.font_size ? Number(App.settings.font_size) : bodySize
    // The selection: the accent, see-through enough to read the text under it.
    readonly property color selection: Qt.alpha(accent, 0.35)
    readonly property color currentLine: Qt.alpha(text, dark ? 0.05 : 0.06)
}
