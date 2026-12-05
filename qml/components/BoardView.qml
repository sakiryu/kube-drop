pragma ComponentBehavior: Bound
import QtQuick
import KubeDrop
import KubeDropUI

Item {
    id: root

    required property Engine engine
    property int cellSize: 22

    function showCallout(label: string, pillColor: color, labelColor: color): void {
        calloutLabel.text = label
        calloutPill.color = pillColor
        calloutLabel.color = labelColor
        calloutAnim.restart()
    }

    readonly property int frameWidth: engine.columns * cellSize + 8
    readonly property int frameHeight: engine.rows * cellSize + 8

    implicitWidth: frameWidth + 3
    implicitHeight: frameHeight + 3

    // Hard mechanical frame shadow
    Rectangle {
        x: 3
        y: 3
        width: root.frameWidth
        height: root.frameHeight
        radius: 8
        color: Theme.ink
    }

    // Recessed charcoal playfield well
    Rectangle {
        id: boardFrame

        property bool pulseFlash: false

        x: 0
        y: 0
        width: root.frameWidth
        height: root.frameHeight
        radius: 8
        color: Theme.screen
        border.width: 2.5
        border.color: pulseFlash ? Theme.vermilion : Theme.ink
        clip: true

        SequentialAnimation {
            id: dropBounceAnim

            NumberAnimation {
                target: boardFrame
                property: "y"
                to: 2.5
                duration: 38
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: boardFrame
                property: "y"
                to: 0
                duration: 68
                easing.type: Easing.OutBack
            }
        }

        SequentialAnimation {
            id: pulseSlamAnim

            PropertyAction {
                target: boardFrame
                property: "pulseFlash"
                value: true
            }
            NumberAnimation {
                target: boardFrame
                property: "y"
                to: 5
                duration: 55
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: boardFrame
                property: "y"
                to: -1.5
                duration: 70
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: boardFrame
                property: "y"
                to: 0
                duration: 95
                easing.type: Easing.OutBack
            }
            PropertyAction {
                target: boardFrame
                property: "pulseFlash"
                value: false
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

        // Tactile sticker-badge callout
        Rectangle {
            id: calloutPill

            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.38
            width: calloutLabel.implicitWidth + 24
            height: 30
            radius: 15
            opacity: 0
            color: Theme.mustard
            border.width: 2
            border.color: Theme.ink

            Text {
                id: calloutLabel

                anchors.centerIn: parent
                color: Theme.ink
                font.pixelSize: 13
                font.bold: true
                font.letterSpacing: 1.2
            }
        }

        ParallelAnimation {
            id: calloutAnim

            SequentialAnimation {
                PropertyAnimation {
                    target: calloutPill
                    property: "opacity"
                    from: 0.0
                    to: 1.0
                    duration: 80
                }
                PauseAnimation {
                    duration: 520
                }
                PropertyAnimation {
                    target: calloutPill
                    property: "opacity"
                    to: 0.0
                    duration: 240
                }
            }

            NumberAnimation {
                target: calloutPill
                property: "y"
                from: boardFrame.height * 0.42
                to: boardFrame.height * 0.30
                duration: 840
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

        function onPulseTriggered(settledCells: int, cascadeLines: int): void {
            pulseSlamAnim.restart()
            if (cascadeLines > 0) {
                root.showCallout(qsTr("CASCADE ×%1!").arg(cascadeLines),
                                 Theme.vermilion, Theme.chassisLight)
            } else {
                root.showCallout(qsTr("PULSE DROP!"), Theme.vermilion, Theme.chassisLight)
            }
        }

        function onLinesCleared(count: int, combo: int, rows: var): void {
            let label = qsTr("CLEAR")
            let bg = Theme.chassisLight
            let fg = Theme.ink

            if (count === 4) {
                label = qsTr("KUBEDROP!")
                bg = Theme.vermilion
                fg = Theme.chassisLight
            } else if (count === 3) {
                label = qsTr("TRIPLE!")
                bg = Theme.sage
                fg = Theme.chassisLight
            } else if (count === 2) {
                label = qsTr("DOUBLE!")
                bg = Theme.mustard
                fg = Theme.ink
            }

            if (combo > 0) {
                label += " ×" + (combo + 1)
            }
            root.showCallout(label, bg, fg)
        }

        function onLevelUp(newLevel: int): void {
            root.showCallout(qsTr("LEVEL %1").arg(newLevel), Theme.mustard, Theme.ink)
        }
    }
}
