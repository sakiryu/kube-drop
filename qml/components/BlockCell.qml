import QtQuick
import KubeDropUI

Item {
    id: root

    required property int pieceType
    required property bool isGhost
    required property bool isClearing

    readonly property bool isEmpty: pieceType === 0
    readonly property color blockColor: Theme.pieceColor(pieceType)

    // Subtle 2x2 pixel center pip inside empty CRT well cells
    Rectangle {
        width: 2
        height: 2
        anchors.centerIn: parent
        color: Theme.wellDot
        visible: root.isEmpty
    }

    // Crisp neon ghost outline with pixel center dot
    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        visible: !root.isEmpty && root.isGhost && !root.isClearing
        color: Qt.rgba(root.blockColor.r, root.blockColor.g, root.blockColor.b, 0.14)
        border.width: 1
        border.color: Qt.rgba(root.blockColor.r, root.blockColor.g, root.blockColor.b, 0.85)

        Rectangle {
            width: 3
            height: 3
            anchors.centerIn: parent
            color: root.blockColor
            opacity: 0.75
        }
    }

    // Classic 8-bit beveled neon jewel pixel block
    Rectangle {
        id: solidBlock

        anchors.fill: parent
        anchors.margins: 0.5
        visible: !root.isEmpty && !root.isGhost
        color: root.isClearing ? "#FFFFFF" : root.blockColor
        border.width: 1
        border.color: root.isClearing ? Theme.neonCyan : Theme.deepShadow

        // Top 2px pixel highlight
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 1
            height: 2
            color: "#FFFFFF"
            opacity: root.isClearing ? 0.0 : 0.58
        }

        // Left 2px pixel highlight
        Rectangle {
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.margins: 1
            width: 2
            color: "#FFFFFF"
            opacity: root.isClearing ? 0.0 : 0.36
        }

        // Bottom 2px pixel shade
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 1
            height: 2
            color: "#000000"
            opacity: root.isClearing ? 0.0 : 0.44
        }

        // Right 2px pixel shade
        Rectangle {
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            anchors.margins: 1
            width: 2
            color: "#000000"
            opacity: root.isClearing ? 0.0 : 0.34
        }

        // Recessed inner pixel facet
        Rectangle {
            anchors.fill: parent
            anchors.margins: 4
            visible: !root.isClearing
            color: "#000000"
            opacity: 0.16
        }

        // Crisp 2x2 top-left retro pixel sparkle
        Rectangle {
            x: 2
            y: 2
            width: 2
            height: 2
            visible: !root.isClearing
            color: "#FFFFFF"
            opacity: 0.92
        }
    }
}
