import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// The top of the window: the notes button, a tab per document, then new/open/save, find and
// the menu.
Rectangle {
    id: bar
    property var win
    property ListModel docs
    property var actions

    implicitHeight: 44
    color: Theme.surface

    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1
        color: Theme.border
        opacity: 0.6
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        spacing: 2

        IconButton {
            iconName: "notes"
            tip: qsTr("Notes (Ctrl+Shift+N)")
            size: 34
            active: bar.win.notesOpen
            onClicked: bar.win.toggleNotes()
        }

        ListView {
            id: tabs
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 6
            orientation: ListView.Horizontal
            spacing: 2
            clip: true
            model: bar.docs
            currentIndex: bar.win.current
            boundsBehavior: Flickable.StopAtBounds
            highlightMoveDuration: Theme.motionBase
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)

            delegate: TabButton {
                id: tab
                required property int index
                required property string name
                required property string path
                required property bool modified
                readonly property bool isCurrent: index === bar.win.current
                width: Math.min(220, Math.max(110, implicitContentWidth + 20))
                height: tabs.height
                hoverEnabled: true
                ToolTip.visible: hovered && path !== ""
                ToolTip.delay: 700
                // "<" + U+2060: this control would take text that looks like HTML as HTML.
                ToolTip.text: path.replace(/</g, "<\u2060")
                Accessible.name: tab.name + (tab.modified ? ", " + qsTr("not saved") : "")
                onClicked: bar.win.current = index
// uq-nav: Ctrl+W closes the tab (Shortcuts.qml)
                TapHandler {
                    acceptedButtons: Qt.MiddleButton
                    onTapped: bar.actions.close(tab.index)
                }
                background: Rectangle {
                    radius: Theme.radiusControl
                    color: tab.isCurrent ? Theme.bg : (tab.hovered ? Qt.alpha(Theme.text, 0.06) : "transparent")
                    // Square at the bottom: the current tab joins the page below it.
                    Rectangle {
                        visible: tab.isCurrent
                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                        height: parent.radius
                        color: parent.color
                    }
                    Rectangle {
                        visible: tab.isCurrent
                        anchors { left: parent.left; right: parent.right; top: parent.top }
                        anchors.leftMargin: parent.radius
                        anchors.rightMargin: parent.radius
                        height: 2
                        color: Theme.accent
                    }
                }
                contentItem: RowLayout {
                    spacing: 6
                    Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 6
                        textFormat: Text.PlainText
                        text: tab.name
                        elide: Text.ElideMiddle
                        color: tab.isCurrent ? Theme.text : Theme.textMuted
                        font.weight: tab.isCurrent ? Font.DemiBold : Font.Normal
                    }
                    Item {
                        implicitWidth: 22
                        implicitHeight: 22
                        Rectangle {
                            // An unsaved document shows a dot until the pointer is on its tab.
                            visible: tab.modified && !tab.hovered
                            anchors.centerIn: parent
                            width: 8; height: 8; radius: 4
                            color: Theme.accent
                        }
                        IconButton {
                            id: closeBtn
                            anchors.centerIn: parent
                            visible: tab.hovered || (tab.isCurrent && !tab.modified)
                            iconName: "close"
                            size: 22
                            tip: qsTr("Close (Ctrl+W)")
                            onClicked: bar.actions.close(tab.index)
                        }
                    }
                }
            }
        }

        IconButton { iconName: "new"; tip: qsTr("New (Ctrl+N)"); size: 34; onClicked: bar.actions.newDocument() }
        IconButton { iconName: "open"; tip: qsTr("Open (Ctrl+O)"); size: 34; onClicked: bar.actions.openDialog() }
        IconButton {
            iconName: "save"
            tip: qsTr("Save (Ctrl+S)")
            size: 34
            enabled: bar.win.doc !== null && (bar.win.doc.modified || bar.win.doc.path === "")
            onClicked: bar.actions.save(bar.win.current)
        }
        IconButton {
            iconName: "search"
            tip: qsTr("Find (Ctrl+F)")
            size: 34
            enabled: bar.win.editor !== null
            onClicked: bar.win.find(false)
        }
        IconButton {
            iconName: "menu"
            tip: qsTr("Menu")
            size: 34
            onClicked: {
                const m = menu.get();
                m.popup(this, width - m.width, height);
            }
            Lazy {
                id: menu
                MainMenu {
                    win: bar.win
                    actions: bar.actions
                }
            }
        }
    }
}
