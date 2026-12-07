import QtQuick
import KubeDropUI

Item {
    id: root

    property int pieceType: 0
    property bool isGhost: false
    property bool isClearing: false
    property color blockColor: Style.pieceColor(pieceType)
    property bool showEmptyDot: true

    readonly property bool isEmpty: blockColor.a === 0
    readonly property int bevel: Math.max(1, Math.round(width / 10))
    readonly property int frameBorder: width >= 26 ? 2 : 1

    // Subtle 2x2 pixel center pip inside empty CRT well cells
    Rectangle {
        width: 2
        height: 2
        anchors.centerIn: parent
        color: Style.wellDot
        visible: root.showEmptyDot && root.isEmpty
    }

    // Crisp neon ghost outline with pixel center dot
    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        visible: !root.isEmpty && root.isGhost && !root.isClearing
        color: Qt.alpha(root.blockColor, 0.14)
        border.width: 1
        border.color: Qt.alpha(root.blockColor, 0.85)

        Rectangle {
            width: 3
            height: 3
            anchors.centerIn: parent
            color: root.blockColor
            opacity: 0.75
        }
    }

    // Canonical 8-bit beveled neon jewel pixel block (scales cleanly for 11px..28px)
    Rectangle {
        anchors.fill: parent
        anchors.margins: 0.5
        visible: !root.isEmpty && !root.isGhost
        color: root.isClearing ? "#FFFFFF" : root.blockColor
        border.width: root.frameBorder
        border.color: root.isClearing ? Style.neonCyan : Style.deepShadow

        Item {
            anchors.fill: parent
            visible: !root.isClearing

            // Top & left pixel specular bevels
            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: root.frameBorder
                height: root.bevel
                color: "#FFFFFF"
                opacity: 0.58
            }
            Rectangle {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.margins: root.frameBorder
                width: root.bevel
                color: "#FFFFFF"
                opacity: 0.36
            }

            // Bottom & right pixel shade bevels
            Rectangle {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: root.frameBorder
                height: root.bevel
                color: "#000000"
                opacity: 0.44
            }
            Rectangle {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                anchors.margins: root.frameBorder
                width: root.bevel
                color: "#000000"
                opacity: 0.34
            }

            // Recessed inner pixel facet on full-size blocks
            Rectangle {
                visible: root.width >= 16
                anchors.fill: parent
                anchors.margins: root.frameBorder + root.bevel + 1
                color: "#000000"
                opacity: 0.16
            }

            // Crisp top-left retro pixel sparkle
            Rectangle {
                x: root.frameBorder + 1
                y: root.frameBorder + 1
                width: root.bevel
                height: root.bevel
                color: "#FFFFFF"
                opacity: 0.92
            }
        }
    }
}
