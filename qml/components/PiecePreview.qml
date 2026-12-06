pragma ComponentBehavior: Bound
import QtQuick
import KubeDropUI

Item {
    id: root

    property string title: ""
    property int pieceType: 0
    property bool dimmed: false
    property bool interactive: false

    signal clicked

    readonly property var cells: Theme.previewCells(pieceType)
    readonly property color blockColor: Theme.pieceColor(pieceType)
    readonly property bool depressed: mouseArea.pressed && root.interactive

    width: 66
    height: 68

    // Neon drop shadow
    Rectangle {
        x: 2
        y: 2
        width: parent.width - 2
        height: parent.height - 2
        color: root.interactive
            ? Qt.rgba(Theme.neonCyan.r, Theme.neonCyan.g, Theme.neonCyan.b, 0.35)
            : Theme.deepShadow
    }

    // Crisp pixel cartridge slot
    Rectangle {
        x: root.depressed ? 2 : 0
        y: root.depressed ? 2 : 0
        width: parent.width - 2
        height: parent.height - 2
        color: Theme.panelBg
        border.width: 2
        border.color: root.interactive ? Theme.neonCyan : Theme.panelBorder

        Behavior on x {
            NumberAnimation {
                duration: 40
                easing.type: Easing.OutQuad
            }
        }

        Behavior on y {
            NumberAnimation {
                duration: 40
                easing.type: Easing.OutQuad
            }
        }

        Text {
            id: titleLabel

            anchors.top: parent.top
            anchors.topMargin: 4
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.title
            color: root.interactive ? Theme.neonCyan : Theme.textMuted
            font.family: Theme.fontPixel
            font.pixelSize: 9
            font.bold: true
        }

        Rectangle {
            anchors.top: titleLabel.bottom
            anchors.topMargin: 3
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 5
            anchors.rightMargin: 5
            anchors.bottomMargin: 5
            color: Theme.wellBg
            border.width: 1
            border.color: Theme.panelBorder

            Item {
                id: gridContainer

                readonly property real cellSize: 11

                width: 4 * cellSize
                height: 2 * cellSize
                anchors.centerIn: parent
                opacity: root.dimmed ? 0.30 : 1.0

                Repeater {
                    model: root.cells

                    delegate: Rectangle {
                        required property var modelData

                        x: modelData.x * gridContainer.cellSize + 0.5
                        y: modelData.y * gridContainer.cellSize + 0.5
                        width: gridContainer.cellSize - 1
                        height: gridContainer.cellSize - 1
                        color: root.blockColor
                        border.width: 1
                        border.color: Theme.deepShadow

                        Rectangle {
                            anchors.top: parent.top
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.margins: 1
                            height: 2
                            color: "#FFFFFF"
                            opacity: 0.52
                        }

                        Rectangle {
                            x: 1.5
                            y: 1.5
                            width: 2
                            height: 2
                            color: "#FFFFFF"
                            opacity: 0.9
                        }
                    }
                }
            }
        }
    }

    MouseArea {
        id: mouseArea

        anchors.fill: parent
        enabled: root.interactive
        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
}
