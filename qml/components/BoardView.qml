pragma ComponentBehavior: Bound
import QtQuick
import KubeDrop
import KubeDropUI

Item {
    id: root

    required property Engine engine
    property int cellSize: 21
    property bool suppressNextClearCallout: false

    function showCallout(label: string, accentColor: color): void {
        calloutLabel.text = label
        calloutShadow.text = label
        calloutLabel.color = accentColor
        calloutBox.border.color = accentColor
        calloutAnim.restart()
    }

    readonly property int frameWidth: engine.columns * cellSize + 8
    readonly property int frameHeight: engine.rows * cellSize + 8

    implicitWidth: frameWidth + 4
    implicitHeight: frameHeight + 4

    // Subtle outer neon cabinet glow halo
    Rectangle {
        x: -2
        y: -2
        width: root.frameWidth + 4
        height: root.frameHeight + 4
        color: "transparent"
        border.width: 2
        border.color: boardFrame.pulseFlash
            ? Qt.rgba(Theme.neonMagenta.r, Theme.neonMagenta.g, Theme.neonMagenta.b, 0.55)
            : Qt.rgba(Theme.neonCyan.r, Theme.neonCyan.g, Theme.neonCyan.b, 0.25)
    }

    // Hard offset cabinet drop shadow
    Rectangle {
        x: 4
        y: 4
        width: root.frameWidth
        height: root.frameHeight
        color: Theme.deepShadow
    }

    // Deep CRT playfield well
    Rectangle {
        id: boardFrame

        property bool pulseFlash: false

        x: 0
        y: 0
        width: root.frameWidth
        height: root.frameHeight
        color: Theme.wellBg
        border.width: 2
        border.color: pulseFlash ? Theme.neonMagenta : Theme.neonCyan
        clip: true

        SequentialAnimation {
            id: dropBounceAnim

            NumberAnimation {
                target: boardFrame
                property: "y"
                to: 3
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
                to: -2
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

        // Pixel arcade floating callout banner
        Rectangle {
            id: calloutBox

            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.38
            width: calloutLabel.implicitWidth + 22
            height: 30
            opacity: 0
            color: Qt.rgba(Theme.bgTop.r, Theme.bgTop.g, Theme.bgTop.b, 0.92)
            border.width: 2
            border.color: Theme.neonYellow

            Text {
                id: calloutShadow

                anchors.centerIn: parent
                anchors.horizontalCenterOffset: 2
                anchors.verticalCenterOffset: 2
                color: Theme.neonMagenta
                font.family: Theme.fontDisplay
                font.pixelSize: 10
                opacity: 0.8
            }

            Text {
                id: calloutLabel

                anchors.centerIn: parent
                color: Theme.neonYellow
                font.family: Theme.fontDisplay
                font.pixelSize: 10
            }
        }

        ParallelAnimation {
            id: calloutAnim

            SequentialAnimation {
                PropertyAnimation {
                    target: calloutBox
                    property: "opacity"
                    from: 0.0
                    to: 1.0
                    duration: 70
                }
                PauseAnimation {
                    duration: 560
                }
                PropertyAnimation {
                    target: calloutBox
                    property: "opacity"
                    to: 0.0
                    duration: 240
                }
            }

            NumberAnimation {
                target: calloutBox
                property: "y"
                from: boardFrame.height * 0.42
                to: boardFrame.height * 0.30
                duration: 870
                easing.type: Easing.OutCubic
            }
        }
    }

    Connections {
        target: root.engine

        function onPieceLocked(dropDistance: int, hardDropped: bool): void {
            if (hardDropped && dropDistance > 0) {
                pulseSlamAnim.stop()
                boardFrame.pulseFlash = false
                dropBounceAnim.restart()
            }
        }

        function onPulseTriggered(settledCells: int, cascadeLines: int): void {
            dropBounceAnim.stop()
            pulseSlamAnim.restart()
            if (cascadeLines > 0) {
                root.suppressNextClearCallout = true
                root.showCallout(qsTr("CASCADE x%1!").arg(cascadeLines), Theme.neonMagenta)
            } else {
                root.showCallout(qsTr("PULSE DROP!"), Theme.neonMagenta)
            }
        }

        function onLinesCleared(count: int, combo: int, rows: var): void {
            if (root.suppressNextClearCallout) {
                root.suppressNextClearCallout = false
                return
            }

            let label = qsTr("CLEAR!")
            let tone = Theme.neonCyan

            if (count > 4) {
                label = qsTr("MEGA x%1!").arg(count)
                tone = Theme.neonMagenta
            } else if (count === 4) {
                label = qsTr("KUBEDROP!")
                tone = Theme.neonYellow
            } else if (count === 3) {
                label = qsTr("TRIPLE!")
                tone = Theme.neonLime
            } else if (count === 2) {
                label = qsTr("DOUBLE!")
                tone = Theme.neonCyan
            }

            if (combo > 0) {
                label += " x" + (combo + 1)
            }
            root.showCallout(label, tone)
        }

        function onLevelUp(newLevel: int): void {
            root.showCallout(qsTr("LEVEL %1!").arg(newLevel), Theme.neonYellow)
        }
    }
}
