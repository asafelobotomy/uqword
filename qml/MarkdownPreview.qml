import QtQuick
import QtQuick.Controls
import Uqword
import "markdown.js" as Md

// Markdown shown formatted, a moment after typing stops (so long notes stay quick to type).
// Pictures are shown only from this computer and links open only web pages and mail
// (Md.previewSource, Md.safeLink): a note from elsewhere reaches nothing by being read.
Flickable {
    id: preview
    property string source
    /// A [[link to a note]] was clicked.
    signal noteLink(string title)
    clip: true
    contentHeight: doc.implicitHeight + 32
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: UqScrollBar {}

    Timer {
        id: settle
        interval: 200
        onTriggered: doc.text = Md.previewSource(preview.source)
    }
    onSourceChanged: settle.restart()
    Component.onCompleted: doc.text = Md.previewSource(source)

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
        onLinkActivated: link => {
            if (Md.noteOf(link) !== "")
                preview.noteLink(Md.noteOf(link));
            else if (Md.safeLink(link))
                Qt.openUrlExternally(link);
        }
        HoverHandler {
            cursorShape: Md.safeLink(doc.hoveredLink) || Md.noteOf(doc.hoveredLink) !== "" ? Qt.PointingHandCursor : Qt.IBeamCursor
        }
    }
}
