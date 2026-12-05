pragma ComponentBehavior: Bound
import QtQuick
import KubeDropUI

Rectangle {
    id: root

    property string title: ""
    property int pieceType: 0
    property bool dimmed: false
    property bool interactive: false

    signal clicked

    readonly property var cells: Theme.previewCells(pieceType)
    readonly property color blockColor: Theme.pieceColor(pieceType)

    width: 68
    height: 70
    radius: Theme.radiusMedium
    color: mouseArea.pressed && interactive ? Theme.surfacePressed : Theme.surface
    border.width: 1
    border.color: interactive && !dimmed ? Theme.boardBorder : Theme.surfaceBorder

    Text {
        id: titleLabel

        anchors.top: parent.top
        anchors.topMargin: 6
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.title
        color: Theme.textMuted
        font.pixelSize: 10
        font.bold: true
        font.letterSpacing: 1.0
    }

    Item {
        id: gridContainer

        readonly property real cellSize: 12

        width: 4 * cellSize
        height: 2 * cellSize
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: titleLabel.bottom
        anchors.topMargin: 10
        opacity: root.dimmed ? 0.35 : 1.0

        Repeater {
            model: root.cells

            delegate: Rectangle {
                required property var modelData

                x: modelData.x * gridContainer.cellSize + 0.5
                y: modelData.y * gridContainer.cellSize + 0.5
                width: gridContainer.cellSize - 1
                height: gridContainer.cellSize - 1
                radius: 2
                color: root.blockColor

                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: 1
                    height: 3
                    radius: 1
                    color: "#FFFFFF"
                    opacity: 0.32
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
