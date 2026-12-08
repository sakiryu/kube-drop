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

    // Centered local preview offsets inside a 4x2 bounding grid indexed by PieceType (0..7).
    readonly property var shapeTable: [
        [],                                                                     // 0: None
        [{x: 0, y: 0.5}, {x: 1, y: 0.5}, {x: 2, y: 0.5}, {x: 3, y: 0.5}],      // 1: I
        [{x: 1, y: 0}, {x: 2, y: 0}, {x: 1, y: 1}, {x: 2, y: 1}],              // 2: O
        [{x: 1.5, y: 0}, {x: 0.5, y: 1}, {x: 1.5, y: 1}, {x: 2.5, y: 1}],      // 3: T
        [{x: 1.5, y: 0}, {x: 2.5, y: 0}, {x: 0.5, y: 1}, {x: 1.5, y: 1}],      // 4: S
        [{x: 0.5, y: 0}, {x: 1.5, y: 0}, {x: 1.5, y: 1}, {x: 2.5, y: 1}],      // 5: Z
        [{x: 0.5, y: 0}, {x: 0.5, y: 1}, {x: 1.5, y: 1}, {x: 2.5, y: 1}],      // 6: J
        [{x: 2.5, y: 0}, {x: 0.5, y: 1}, {x: 1.5, y: 1}, {x: 2.5, y: 1}]       // 7: L
    ]
    readonly property var cells: (pieceType >= 1 && pieceType < shapeTable.length)
        ? shapeTable[pieceType]
        : shapeTable[0]
    property real pressShift: (mouseArea.pressed && root.interactive) ? 2 : 0

    Behavior on pressShift {
        NumberAnimation {
            duration: 40
            easing.type: Easing.OutQuad
        }
    }

    width: 66
    height: 68

    // Drop shadow
    Rectangle {
        x: 2
        y: 2
        width: parent.width - 2
        height: parent.height - 2
        color: root.interactive ? Qt.alpha(Style.neonCyan, 0.35) : Style.deepShadow
    }

    // Preview frame
    Rectangle {
        x: root.pressShift
        y: root.pressShift
        width: parent.width - 2
        height: parent.height - 2
        color: Style.panelBg
        border.width: 2
        border.color: root.interactive ? Style.neonCyan : Style.panelBorder

        Text {
            id: titleLabel

            anchors.top: parent.top
            anchors.topMargin: 4
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.title
            color: root.interactive ? Style.neonCyan : Style.textMuted
            font.family: Style.fontPixel
            font.pixelSize: 9
            font.bold: true
        }

        Rectangle {
            anchors.top: titleLabel.bottom
            anchors.topMargin: 3
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 5
            color: Style.wellBg
            border.width: 1
            border.color: Style.panelBorder

            Item {
                id: gridContainer

                readonly property real cellSize: 11

                width: 4 * cellSize
                height: 2 * cellSize
                anchors.centerIn: parent
                opacity: root.dimmed ? 0.30 : 1.0

                Repeater {
                    model: 4

                    delegate: BlockCell {
                        required property int index

                        readonly property bool hasCell: index < root.cells.length

                        visible: hasCell
                        x: hasCell ? root.cells[index].x * gridContainer.cellSize : 0
                        y: hasCell ? root.cells[index].y * gridContainer.cellSize : 0
                        width: gridContainer.cellSize
                        height: gridContainer.cellSize
                        pieceType: hasCell ? root.pieceType : 0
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
