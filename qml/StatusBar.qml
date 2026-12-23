import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword
import "logic.js" as Logic

// The bottom line: where the cursor is, the word count, and the document's language, encoding,
// line endings and indent, each a button that changes it.
Rectangle {
    id: bar
    property var win
    property var actions
    readonly property var ed: win.editor
    readonly property var doc: win.doc

    implicitHeight: 28
    color: Theme.surface

    // Counting words on every key press is wasted work on a big file: a moment after typing.
    property string countText: ""
    Timer {
        id: countSoon
        interval: 400
        onTriggered: bar.countText = bar.ed ? Logic.counts(bar.ed.plainText()) : ""
    }
    Connections {
        target: bar.ed ? bar.ed.area : null
        function onTextChanged() { countSoon.restart(); }
    }
    onEdChanged: countSoon.restart()

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 6
        spacing: 4

        // Vim's mode, or the : and / line being typed.
        Small {
            visible: text !== ""
            text: bar.ed ? bar.ed.modal.status : ""
            color: Theme.accent
            font.weight: Font.DemiBold
            font.family: Theme.fontMono
            Layout.rightMargin: 8
        }
        Small {
            text: bar.ed ? Logic.position(bar.ed.line, bar.ed.column,
                                          Math.abs(bar.ed.area.selectionEnd - bar.ed.area.selectionStart)) : ""
// uq-nav: Ctrl+G (Alt+G with nano keys) goes to a line (Shortcuts.qml)
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: bar.win.goToLine() }
        }
        Small { text: "·"; visible: bar.countText !== "" }
        Small { text: bar.countText }
        Small {
            visible: bar.doc !== null && bar.doc.readOnly
            text: qsTr("Read-only")
            color: Theme.warning
        }
        Item { Layout.fillWidth: true }

        Chip {
            text: bar.win.zoom === 1 ? "" : Math.round(bar.win.zoom * 100) + "%"
            visible: text !== ""
            onClicked: bar.win.zoom = 1
        }
        Chip {
            text: bar.doc ? (bar.doc.language || qsTr("Plain text")) : ""
            onClicked: bar.win.pickLanguage()
        }
        Chip {
            text: App.settings.indent === "tabs" ? qsTr("Tabs: %1").arg(App.settings.tab_width)
                                                 : qsTr("Spaces: %1").arg(App.settings.tab_width)
            onClicked: indentMenu.popup()
            Menu {
                id: indentMenu
                delegate: UqMenuItem {}
                UqMenuItem { text: qsTr("Indent with spaces"); checkable: true; checked: App.settings.indent === "spaces"; onTriggered: App.setSetting("indent", "spaces") }
                UqMenuItem { text: qsTr("Indent with tabs"); checkable: true; checked: App.settings.indent === "tabs"; onTriggered: App.setSetting("indent", "tabs") }
                MenuSeparator {}
                Repeater {
                    model: ["2", "4", "8"]
                    delegate: UqMenuItem {
                        required property string modelData
                        text: qsTr("Width %1").arg(modelData)
                        checkable: true
                        checked: App.settings.tab_width === modelData
                        onTriggered: App.setSetting("tab_width", modelData)
                    }
                }
            }
        }
        Chip {
            text: bar.doc ? bar.doc.encoding : ""
            onClicked: encMenu.popup()
            Menu {
                id: encMenu
                delegate: UqMenuItem {}
                Repeater {
                    model: ["UTF-8", "UTF-8 BOM", "UTF-16LE", "UTF-16BE", "ISO-8859-1"]
                    delegate: UqMenuItem {
                        required property string modelData
                        text: qsTr("Save as %1").arg(modelData)
                        checkable: true
                        checked: bar.doc !== null && bar.doc.encoding === modelData
                        onTriggered: {
                            bar.actions.docs.setProperty(bar.win.current, "encoding", modelData);
                            bar.ed.area.textDocument.modified = true;
                        }
                    }
                }
            }
        }
        Chip {
            text: bar.doc ? bar.doc.eol : ""
            onClicked: eolMenu.popup()
            Menu {
                id: eolMenu
                delegate: UqMenuItem {}
                Repeater {
                    model: [["LF", qsTr("Linux and macOS (LF)")], ["CRLF", qsTr("Windows (CRLF)")], ["CR", qsTr("Old Mac (CR)")]]
                    delegate: UqMenuItem {
                        required property var modelData
                        text: modelData[1]
                        checkable: true
                        checked: bar.doc !== null && bar.doc.eol === modelData[0]
                        onTriggered: {
                            bar.actions.docs.setProperty(bar.win.current, "eol", modelData[0]);
                            bar.ed.area.textDocument.modified = true;
                        }
                    }
                }
            }
        }
    }

    component Small: Label {
        color: Theme.textMuted
        font.pointSize: Theme.smallSize
    }
    component Chip: AbstractButton {
        id: chip
        hoverEnabled: true
        focusPolicy: Qt.TabFocus
        Keys.onReturnPressed: click()
        Keys.onEnterPressed: click()
        implicitHeight: 22
        implicitWidth: lbl.implicitWidth + 16
        background: Rectangle {
            radius: Theme.radiusInner
            color: Qt.alpha(Theme.text, chip.down ? 0.16 : chip.hovered ? 0.08 : 0)
            border.color: Theme.accent
            border.width: chip.visualFocus ? 2 : 0
        }
        contentItem: Label {
            id: lbl
            textFormat: Text.PlainText
            text: chip.text
            horizontalAlignment: Text.AlignHCenter
            color: Theme.textMuted
            font.pointSize: Theme.smallSize
        }
    }
}
