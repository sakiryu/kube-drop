import QtQuick
import KubeDropUI

Rectangle {
    id: root

    property string text: ""
    property bool primary: false
    property bool compact: false
    property int fontSize: compact ? 13 : 15

    signal clicked

    implicitWidth: compact ? 36 : 160
    implicitHeight: compact ? 34 : 44
    radius: compact ? 8 : Theme.radiusMedium
    color: {
        if (primary) {
            return mouseArea.pressed ? Theme.accentPressed : Theme.accent
        }
        return mouseArea.pressed ? Theme.surfacePressed : Theme.surface
    }
    border.width: primary ? 0 : 1
    border.color: Theme.surfaceBorder
    scale: mouseArea.pressed ? 0.96 : 1.0

    Behavior on scale {
        NumberAnimation {
            duration: 70
            easing.type: Easing.OutQuad
        }
    }

    Text {
        anchors.centerIn: parent
        text: root.text
        color: root.primary ? "#07111F" : Theme.textPrimary
        font.pixelSize: root.fontSize
        font.bold: true
        font.letterSpacing: root.compact ? 0 : 0.6
    }

    MouseArea {
        id: mouseArea

        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
