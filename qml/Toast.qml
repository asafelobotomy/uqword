import QtQuick
import QtQuick.Controls
import Uqword

// A short message at the bottom of the window that fades out by itself.
Rectangle {
    id: toast
    function show(text) {
        label.text = text;
        opacity = 1;
        hide.restart();
    }
    parent: Overlay.overlay
    anchors.horizontalCenter: parent ? parent.horizontalCenter : undefined
    y: parent ? parent.height - height - 48 : 0
    z: 100
    width: Math.min(label.implicitWidth + 32, (parent ? parent.width : 400) - 40)
    height: label.implicitHeight + 18
    radius: Theme.radius
    color: Theme.overlay
    border.color: Theme.border
    opacity: 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: Theme.motionSlow; easing.type: Theme.easing } }
    Label {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, toast.width - 32)
        wrapMode: Text.Wrap
        color: Theme.text
    }
    Timer {
        id: hide
        interval: 3500
        onTriggered: toast.opacity = 0
    }
}
