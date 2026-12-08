import QtQuick
import KubeDropUI

Item {
    id: root

    property string label: ""
    property string value: ""
    property string caption: ""
    property color valueColor: Style.neonYellow
    property int labelSize: 9
    property int valueSize: 10

    implicitWidth: Math.max(labelText.implicitWidth,
                            valueText.implicitWidth,
                            captionText.visible ? captionText.implicitWidth : 0) + 4
    implicitHeight: contentColumn.implicitHeight

    Column {
        id: contentColumn

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4

        Text {
            id: labelText

            width: Math.max(0, parent.width - 4)
            anchors.horizontalCenter: parent.horizontalCenter
            horizontalAlignment: Text.AlignHCenter
            text: root.label
            color: Style.textMuted
            font.family: Style.fontPixel
            font.pixelSize: root.labelSize
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 6
        }

        Text {
            id: valueText

            objectName: "statValueText"
            width: Math.max(0, parent.width - 4)
            anchors.horizontalCenter: parent.horizontalCenter
            horizontalAlignment: Text.AlignHCenter
            text: root.value
            color: root.valueColor
            font.family: Style.fontDisplay
            font.pixelSize: root.valueSize
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 6
        }

        Text {
            id: captionText

            visible: root.caption.length > 0
            width: Math.max(0, parent.width - 4)
            anchors.horizontalCenter: parent.horizontalCenter
            horizontalAlignment: Text.AlignHCenter
            text: root.caption
            color: Style.textMuted
            font.family: Style.fontPixel
            font.pixelSize: 9
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 6
        }
    }
}
