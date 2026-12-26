import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqword

// Shown above a document whose file something else changed or removed while it had edits here,
// or whose unsaved edits came back after uQword stopped without saving them, or ("reduced") that
// holds parts uQword can't show or keep, so that saving it from here would remove them.
Rectangle {
    id: bar
    property string kind    // "changed", "gone", "recovered" or "reduced"
    property string name
    property string lost    // for "reduced": what the file holds, as App.readFile's `lost`
    readonly property var lostNames: ({
        "pictures": qsTr("pictures"), "drawings": qsTr("drawings or charts"), "footnotes": qsTr("footnotes"),
        "comments": qsTr("comments"), "changes": qsTr("tracked changes"),
        "headers": qsTr("page headers or footers")
    })
    function lostText() {
        const names = lost.split(" ").filter(k => k !== "").map(k => lostNames[k] || k);
        return names.length > 1 ? qsTr("%1 and %2").arg(names.slice(0, -1).join(", ")).arg(names[names.length - 1])
                                : names.join("");
    }
    signal reload()
    signal keep()

    implicitHeight: row.implicitHeight + 16
    color: Qt.alpha(Theme.warning, 0.14)

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Qt.alpha(Theme.warning, 0.5)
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
            text: bar.kind === "gone"
                  ? qsTr("%1 was deleted or moved. Your text is still here; saving writes the file again.").arg(bar.name)
                  : bar.kind === "reduced"
                  ? qsTr("%1 has %2, which uQword can't keep. Saving here removes them from the file.").arg(bar.name).arg(bar.lostText())
                  : bar.kind === "recovered"
                  ? qsTr("Unsaved changes to %1 from last time are back. They aren't in the file yet.").arg(bar.name)
                  : qsTr("%1 changed on disk since you opened it, and you have edits here.").arg(bar.name)
        }
        PillButton {
            visible: bar.kind !== "gone"
            text: bar.kind === "reduced" ? qsTr("Save a copy…")
                : bar.kind === "recovered" ? qsTr("Use the saved file") : qsTr("Reload (lose my edits)")
            onClicked: bar.reload()
        }
        PillButton {
            primary: true
            text: bar.kind === "gone" ? qsTr("OK") : bar.kind === "reduced" ? qsTr("Save here anyway")
                : bar.kind === "recovered" ? qsTr("Keep changes") : qsTr("Keep mine")
            onClicked: bar.keep()
        }
    }
}
