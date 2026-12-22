import QtQuick
import QtQuick.Layouts
import Uqword
import "nano.js" as Nano

// nano's key help along the bottom, when the keys setting is nano (Ctrl+G hides it).
Rectangle {
    implicitHeight: flow.implicitHeight + 10
    color: Theme.surface

    Rectangle { width: parent.width; height: 1; color: Theme.border }

    Flow {
        id: flow
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 12 }
        spacing: 14
        Repeater {
            model: Nano.HELP
            delegate: Row {
                required property var modelData
                spacing: 5
                Text {
                    textFormat: Text.PlainText
                    text: modelData[0]
                    color: Theme.accentText
                    font.family: Theme.fontMono
                    font.pointSize: Theme.bodySize - 1
                    font.weight: Font.DemiBold
                    leftPadding: 4; rightPadding: 4
                    Rectangle { anchors.fill: parent; z: -1; radius: 3; color: Theme.accent }
                }
                Text {
                    textFormat: Text.PlainText
                    text: modelData[1]
                    color: Theme.textMuted
                    font.pointSize: Theme.bodySize - 1
                }
            }
        }
    }
}
