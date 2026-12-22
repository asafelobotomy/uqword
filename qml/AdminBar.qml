import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// Above a file you can't change (a system file such as /etc/hosts): edit it anyway, and saving
// asks for the administrator password (pkexec). While editing so, it says so.
Rectangle {
    id: bar
    property string name
    property bool admin
    signal editAsAdmin()

    implicitHeight: row.implicitHeight + 14
    color: Qt.alpha(bar.admin ? Theme.error : Theme.accent, 0.12)

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Qt.alpha(bar.admin ? Theme.error : Theme.accent, 0.4)
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 10
        spacing: 8

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.text
            textFormat: Text.PlainText
            text: bar.admin
                  ? qsTr("Editing %1 as administrator. Saving asks for your password.").arg(bar.name)
                  : qsTr("%1 belongs to the system, so it opened read-only.").arg(bar.name)
        }
        PillButton {
            visible: !bar.admin
            text: qsTr("Edit as administrator")
            onClicked: bar.editAsAdmin()
        }
    }
}
