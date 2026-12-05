import QtQuick
import KubeDropUI

Item {
    id: root

    required property int pieceType
    required property bool isGhost
    required property bool isClearing

    readonly property bool isEmpty: pieceType === 0
    readonly property color blockColor: Theme.pieceColor(pieceType)

    // Recessed empty cell background
    Rectangle {
        anchors.fill: parent
        anchors.margins: 0.75
        radius: 3
        color: Theme.emptyCell
        border.width: 1
        border.color: Theme.emptyCellBorder
    }

    // Projected ghost landing outline
    Rectangle {
        anchors.fill: parent
        anchors.margins: 1.5
        radius: 3
        visible: !root.isEmpty && root.isGhost && !root.isClearing
        color: Qt.rgba(root.blockColor.r, root.blockColor.g, root.blockColor.b, 0.14)
        border.width: 1.5
        border.color: Qt.rgba(root.blockColor.r, root.blockColor.g, root.blockColor.b, 0.72)
    }

    // Active or locked beveled acrylic block
    Rectangle {
        id: solidBlock

        anchors.fill: parent
        anchors.margins: 1
        radius: 3
        visible: !root.isEmpty && !root.isGhost
        color: root.isClearing ? "#FFFFFF" : root.blockColor
        scale: root.isClearing ? 0.92 : 1.0
        opacity: root.isClearing ? 0.92 : 1.0

        Behavior on scale {
            NumberAnimation {
                duration: 140
                easing.type: Easing.OutQuad
            }
        }

        // Top specular highlight
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 1.5
            height: Math.max(2, parent.height * 0.22)
            radius: 2
            color: "#FFFFFF"
            opacity: root.isClearing ? 0.6 : 0.30
        }

        // Bottom bevel shade
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 1
            height: Math.max(2, parent.height * 0.18)
            radius: 2
            color: "#000000"
            opacity: root.isClearing ? 0.0 : 0.24
        }
    }
}
