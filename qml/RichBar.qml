import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// Formatting for rich text documents (.odt): paragraph style, font, size, bold, italic,
// underline, strike-through, text colour and highlight, alignment, lists, indents and clearing.
// Each acts on the selection, or on the word at the cursor (paragraph settings on the paragraph).
Rectangle {
    id: bar
    property var editor
    readonly property var rich: editor ? editor.richHelper : null
    /// What the text at the cursor looks like (RichHelper.formatAt).
    property var fmt: ({})
    readonly property var sizes: [8, 9, 10, 11, 12, 14, 16, 18, 20, 24, 28, 32, 36, 48, 72]

    implicitHeight: 40
    color: Theme.bg

    function refresh() {
        fmt = rich && editor ? rich.formatAt(Math.max(0, editor.area.selectionStart)) : {};
    }
    function run(f) {
        if (!rich)
            return;
        const a = editor.area;
        f(a.selectionStart, a.selectionEnd);
        refresh();
        a.forceActiveFocus();
    }
    onEditorChanged: refresh()
    Connections {
        target: bar.editor ? bar.editor.area : null
        function onCursorPositionChanged() { bar.refresh(); }
        function onSelectionStartChanged() { bar.refresh(); }
    }
    Connections {
        target: bar.rich
        function onFormatChanged() { bar.refresh(); }
    }

    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1
        color: Theme.border
        opacity: 0.4
    }

    Flickable {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        contentWidth: row.implicitWidth
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        RowLayout {
            id: row
            height: parent.height
            spacing: 2

            UqCombo {
                Layout.preferredWidth: 124
                Layout.preferredHeight: 30
                focusPolicy: Qt.TabFocus
                model: [qsTr("Body text"), qsTr("Heading 1"), qsTr("Heading 2"), qsTr("Heading 3")]
                currentIndex: Math.min(3, bar.fmt.heading || 0)
                onActivated: i => bar.run((s, e) => bar.rich.setHeading(s, e, i))
            }
            UqCombo {
                id: family
                Layout.preferredWidth: 170
                Layout.preferredHeight: 30
                focusPolicy: Qt.TabFocus
                model: Qt.fontFamilies()
                currentIndex: Math.max(0, model.indexOf(bar.fmt.family || ""))
                displayText: bar.fmt.family || ""
                onActivated: i => bar.run((s, e) => bar.rich.setFamily(s, e, family.model[i]))
            }
            UqCombo {
                id: size
                Layout.preferredWidth: 72
                Layout.preferredHeight: 30
                focusPolicy: Qt.TabFocus
                model: bar.sizes
                displayText: bar.fmt.size ? String(Math.round(bar.fmt.size * 10) / 10) : ""
                onActivated: i => bar.run((s, e) => bar.rich.setSize(s, e, bar.sizes[i]))
            }
            Sep {}
            Toggle { iconName: "bold"; tip: qsTr("Bold (Ctrl+B)"); on: bar.fmt.bold === true; what: "bold" }
            Toggle { iconName: "italic"; tip: qsTr("Italic (Ctrl+I)"); on: bar.fmt.italic === true; what: "italic" }
            Toggle { iconName: "underline"; tip: qsTr("Underline (Ctrl+U)"); on: bar.fmt.underline === true; what: "underline" }
            Toggle { iconName: "strike"; tip: qsTr("Strike through"); on: bar.fmt.strike === true; what: "strike" }
            Swatches { iconName: "text-color"; tip: qsTr("Text colour"); fill: false }
            Swatches { iconName: "highlight"; tip: qsTr("Highlight"); fill: true }
            Sep {}
            Align { iconName: "align-left"; value: "left"; tip: qsTr("Align left") }
            Align { iconName: "align-center"; value: "center"; tip: qsTr("Centre") }
            Align { iconName: "align-right"; value: "right"; tip: qsTr("Align right") }
            Align { iconName: "align-justify"; value: "justify"; tip: qsTr("Justify") }
            Sep {}
            IconButton {
                iconName: "list"; tip: qsTr("Bulleted list"); size: 32; active: bar.fmt.list === "bullet"
                onClicked: bar.run((s, e) => bar.rich.setList(s, e, bar.fmt.list === "bullet" ? "none" : "bullet"))
            }
            IconButton {
                iconName: "list-ordered"; tip: qsTr("Numbered list"); size: 32; active: bar.fmt.list === "number"
                onClicked: bar.run((s, e) => bar.rich.setList(s, e, bar.fmt.list === "number" ? "none" : "number"))
            }
            IconButton { iconName: "outdent"; tip: qsTr("Less indent"); size: 32; onClicked: bar.run((s, e) => bar.rich.indent(s, e, -1)) }
            IconButton { iconName: "indent"; tip: qsTr("More indent"); size: 32; onClicked: bar.run((s, e) => bar.rich.indent(s, e, 1)) }
            Sep {}
            IconButton { iconName: "clear-format"; tip: qsTr("Clear formatting"); size: 32; onClicked: bar.run((s, e) => bar.rich.clear(s, e)) }
        }
    }

    component Sep: Rectangle {
        Layout.preferredWidth: 1
        Layout.preferredHeight: 20
        Layout.leftMargin: 6
        Layout.rightMargin: 6
        color: Theme.border
    }
    component Toggle: IconButton {
        property bool on
        property string what
        size: 32
        active: on
        onClicked: bar.run((s, e) => bar.rich.toggle(s, e, what))
    }
    component Align: IconButton {
        property string value
        size: 32
        active: (bar.fmt.align || "left") === value
        onClicked: bar.run((s, e) => bar.rich.setAlign(s, e, value))
    }
    component Swatches: IconButton {
        id: sw
        property bool fill
        size: 32
        onClicked: pop.open()
        Popup {
            id: pop
            y: sw.height + 4
            // The keyboard comes along: Tab goes through the colours, Return or Space picks one.
            focus: true
            padding: 8
            background: Rectangle { color: Theme.surface; radius: Theme.radius; border.color: Theme.border }
            contentItem: Grid {
                columns: 6
                spacing: 6
                Repeater {
                    model: ["#000000", "#5c5c5c", "#c0392b", "#e67e22", "#f1c40f", "#27ae60",
                            "#16a085", "#2980b9", "#8e44ad", "#d35400", "#ffffff", "#fff3a3"]
                    delegate: Rectangle {
                        required property string modelData
                        width: 22; height: 22; radius: 4
                        color: modelData
                        border.color: Theme.border
                        UqTapArea {
                            anchors.fill: parent
                            name: qsTr("Colour %1").arg(parent.modelData)
                            onActivated: { pop.close(); bar.run((s, e) => bar.rich.setColor(s, e, parent.color, sw.fill)); }
                        }
                    }
                }
                Button {
                    text: sw.fill ? qsTr("None") : qsTr("Auto")
                    flat: true
                    focusPolicy: Qt.TabFocus
                    onClicked: { pop.close(); bar.run((s, e) => bar.rich.setColor(s, e, "transparent", sw.fill)); }
                }
            }
        }
    }
}
