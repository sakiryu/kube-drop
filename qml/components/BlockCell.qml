import QtQuick
import KubeDropUI

Item {
    id: root

    required property int pieceType
    required property bool isGhost
    required property bool isClearing

    readonly property bool isEmpty: pieceType === 0
    readonly property color blockColor: Theme.pieceColor(pieceType)

    // Subtle dot-matrix pip inside every empty well cell
    Rectangle {
        width: 2.5
        height: 2.5
        radius: 1.25
        anchors.centerIn: parent
        color: Theme.screenDot
        visible: root.isEmpty
    }

    // Crisp ghost landing frame with center target pip
    Rectangle {
        anchors.fill: parent
        anchors.margins: 1.5
        radius: 3
        visible: !root.isEmpty && root.isGhost && !root.isClearing
        color: Qt.rgba(root.blockColor.r, root.blockColor.g, root.blockColor.b, 0.12)
        border.width: 1.5
        border.color: Qt.rgba(root.blockColor.r, root.blockColor.g, root.blockColor.b, 0.78)

        Rectangle {
            width: 3
            height: 3
            radius: 1.5
            anchors.centerIn: parent
            color: root.blockColor
            opacity: 0.75
        }
    }

    // Matte Bauhaus toy-block tile with ink outline and subtle piece motif
    Rectangle {
        id: solidBlock

        anchors.fill: parent
        anchors.margins: 0.5
        radius: 3.5
        visible: !root.isEmpty && !root.isGhost
        color: root.isClearing ? "#FFFDF7" : root.blockColor
        border.width: 1.5
        border.color: Theme.ink
        scale: root.isClearing ? 0.90 : 1.0

        Behavior on scale {
            NumberAnimation {
                duration: 130
                easing.type: Easing.OutQuad
            }
        }

        // Top tactile lip highlight
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 2
            anchors.leftMargin: 3
            anchors.rightMargin: 3
            height: 2.5
            radius: 1
            color: "#FFFFFF"
            opacity: root.isClearing ? 0.0 : 0.38
        }

        // Bottom bevel shade
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottomMargin: 1.5
            anchors.leftMargin: 2.5
            anchors.rightMargin: 2.5
            height: 2.5
            radius: 1
            color: Theme.ink
            opacity: root.isClearing ? 0.0 : 0.22
        }

        // Subtle per-piece geometric motif (colorblind-friendly + toy-block character)
        Item {
            anchors.centerIn: parent
            width: parent.width * 0.48
            height: parent.height * 0.48
            visible: !root.isClearing
            opacity: 0.34

            // I: horizontal capsule bar
            Rectangle {
                visible: root.pieceType === 1
                anchors.centerIn: parent
                width: parent.width
                height: 3
                radius: 1.5
                color: "#FFFFFF"
            }

            // O: hollow square frame
            Rectangle {
                visible: root.pieceType === 2
                anchors.fill: parent
                radius: 1.5
                color: "transparent"
                border.width: 1.5
                border.color: Theme.ink
            }

            // T: centered solid dot
            Rectangle {
                visible: root.pieceType === 3
                anchors.centerIn: parent
                width: 5
                height: 5
                radius: 2.5
                color: "#FFFFFF"
            }

            // S: twin diagonal pips (top-right, bottom-left)
            Item {
                visible: root.pieceType === 4
                anchors.fill: parent

                Rectangle {
                    anchors.top: parent.top
                    anchors.right: parent.right
                    width: 3.5
                    height: 3.5
                    radius: 1.75
                    color: "#FFFFFF"
                }
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    width: 3.5
                    height: 3.5
                    radius: 1.75
                    color: "#FFFFFF"
                }
            }

            // Z: twin diagonal pips (top-left, bottom-right)
            Item {
                visible: root.pieceType === 5
                anchors.fill: parent

                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    width: 3.5
                    height: 3.5
                    radius: 1.75
                    color: "#FFFFFF"
                }
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    width: 3.5
                    height: 3.5
                    radius: 1.75
                    color: "#FFFFFF"
                }
            }

            // J: vertical capsule bar
            Rectangle {
                visible: root.pieceType === 6
                anchors.centerIn: parent
                width: 3
                height: parent.height
                radius: 1.5
                color: "#FFFFFF"
            }

            // L: hollow circle ring
            Rectangle {
                visible: root.pieceType === 7
                anchors.centerIn: parent
                width: 7
                height: 7
                radius: 3.5
                color: "transparent"
                border.width: 1.5
                border.color: "#FFFFFF"
            }
        }
    }
}
