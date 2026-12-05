pragma ComponentBehavior: Bound
import QtQuick
import KubeDrop
import KubeDropUI

Item {
    id: root

    required property Engine engine
    property int cellSize: 24

    function showCallout(label: string, accentColor: color): void {
        calloutText.text = label
        calloutText.color = accentColor
        calloutAnim.restart()
    }

    implicitWidth: engine.columns * cellSize + 8
    implicitHeight: engine.rows * cellSize + 8

    Rectangle {
        id: boardFrame

        width: root.engine.columns * root.cellSize + 8
        height: root.engine.rows * root.cellSize + 8
        x: 0
        y: 0
        radius: 8
        color: Theme.boardBg
        border.width: 2
        border.color: Theme.boardBorder
        clip: true

        SequentialAnimation {
            id: dropBounceAnim

            NumberAnimation {
                target: boardFrame
                property: "y"
                to: 3
                duration: 40
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: boardFrame
                property: "y"
                to: 0
                duration: 70
                easing.type: Easing.OutBack
            }
        }

        Grid {
            id: cellGrid

            x: 4
            y: 4
            columns: root.engine.columns
            rows: root.engine.rows
            width: root.engine.columns * root.cellSize
            height: root.engine.rows * root.cellSize

            Repeater {
                model: root.engine.boardModel

                delegate: BlockCell {
                    width: root.cellSize
                    height: root.cellSize
                }
            }
        }

        // Floating line-clear / combo / level-up callout
        Text {
            id: calloutText

            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.36
            opacity: 0
            font.pixelSize: 18
            font.bold: true
            font.letterSpacing: 1.4
            style: Text.Outline
            styleColor: "#090F1D"
        }

        ParallelAnimation {
            id: calloutAnim

            SequentialAnimation {
                PropertyAnimation {
                    target: calloutText
                    property: "opacity"
                    from: 0.0
                    to: 1.0
                    duration: 90
                }
                PauseAnimation {
                    duration: 420
                }
                PropertyAnimation {
                    target: calloutText
                    property: "opacity"
                    to: 0.0
                    duration: 240
                }
            }

            NumberAnimation {
                target: calloutText
                property: "y"
                from: boardFrame.height * 0.40
                to: boardFrame.height * 0.30
                duration: 750
                easing.type: Easing.OutCubic
            }
        }
    }

    Connections {
        target: root.engine

        function onPieceLocked(dropDistance: int, hardDropped: bool): void {
            if (hardDropped && dropDistance > 0) {
                dropBounceAnim.restart()
            }
        }

        function onLinesCleared(count: int, combo: int, rows: var): void {
            let title = ""
            let tone = Theme.accent
            if (count === 4) {
                title = qsTr("KUBEDROP!")
                tone = Theme.accentWarm
            } else if (count === 3) {
                title = qsTr("TRIPLE!")
                tone = Theme.success
            } else if (count === 2) {
                title = qsTr("DOUBLE!")
                tone = Theme.accent
            } else {
                title = qsTr("CLEAR")
                tone = Theme.textPrimary
            }

            if (combo > 0) {
                title += "  ×" + (combo + 1)
            }
            root.showCallout(title, tone)
        }

        function onLevelUp(newLevel: int): void {
            root.showCallout(qsTr("LEVEL %1").arg(newLevel), Theme.accentWarm)
        }
    }
}
