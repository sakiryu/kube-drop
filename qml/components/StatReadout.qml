import QtQuick
import KubeDropUI

Column {
    id: root

    property string label: ""
    property string value: ""
    property string caption: ""
    property color valueColor: Theme.neonYellow
    property int labelSize: 9
    property int valueSize: 10

    spacing: 4

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.label
        color: Theme.textMuted
        font.family: Theme.fontPixel
        font.pixelSize: root.labelSize
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.value
        color: root.valueColor
        font.family: Theme.fontDisplay
        font.pixelSize: root.valueSize
    }

    Text {
        visible: root.caption.length > 0
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.caption
        color: Theme.textMuted
        font.family: Theme.fontPixel
        font.pixelSize: 9
    }
}
