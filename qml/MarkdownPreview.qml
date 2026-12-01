import QtQuick
import QtQuick.Controls
import Uqword

// Markdown shown formatted, a moment after typing stops (so long notes stay quick to type).
Flickable {
    id: preview
    property string source
    clip: true
    contentHeight: doc.implicitHeight + 32
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { minimumSize: 0.04 }

    Timer {
        id: settle
        interval: 200
        onTriggered: doc.text = preview.source
    }
    onSourceChanged: settle.restart()
    Component.onCompleted: doc.text = source

    TextEdit {
        id: doc
        x: 20
        y: 16
        width: preview.width - 40
        readOnly: true
        selectByMouse: true
        textFormat: TextEdit.MarkdownText
        wrapMode: TextEdit.Wrap
        color: Theme.text
        selectionColor: Theme.selection
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize + 1
        onLinkActivated: link => Qt.openUrlExternally(link)
        HoverHandler {
            cursorShape: doc.hoveredLink ? Qt.PointingHandCursor : Qt.IBeamCursor
        }
    }
}
