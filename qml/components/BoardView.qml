pragma ComponentBehavior: Bound
import QtQuick
import KubeDrop
import KubeDropUI

Item {
    id: root

    required property Engine engine
    property int cellSize: 21

    function showCallout(label: string, accentColor: color): void {
        calloutLabel.text = label
        calloutLabel.color = accentColor
        calloutAnim.restart()
    }

    readonly property int frameWidth: engine.columns * cellSize + 8
    readonly property int frameHeight: engine.rows * cellSize + 8

    implicitWidth: frameWidth + 4
    implicitHeight: frameHeight + 4

    // Outer border halo tracking boardFrame bounce
    Rectangle {
        id: outerHalo

        x: boardFrame.x - 2
        y: boardFrame.y - 2
        width: root.frameWidth + 4
        height: root.frameHeight + 4
        color: "transparent"
        border.width: 2
        border.color: Qt.alpha(boardFrame.border.color, boardFrame.pulseFlash ? 0.55 : 0.25)
    }

    // Drop shadow (stays anchored for tactile press-into-shadow impact)
    Rectangle {
        x: 4
        y: 4
        width: root.frameWidth
        height: root.frameHeight
        color: Style.deepShadow
    }

    // Playfield container
    Rectangle {
        id: boardFrame

        property bool pulseFlash: false

        x: 0
        y: 0
        width: root.frameWidth
        height: root.frameHeight
        color: Style.wellBg
        border.width: 2
        border.color: pulseFlash ? Style.neonMagenta : Style.neonCyan
        clip: true

        SequentialAnimation {
            id: dropBounceAnim

            onStopped: boardFrame.y = 0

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

        ParallelAnimation {
            id: pulseSlamAnim

            onStopped: {
                boardFrame.pulseFlash = false
                boardFrame.y = 0
                pulseWave.opacity = 0
                pulseWave.y = -pulseWave.height
                pulseTint.opacity = 0
            }

            SequentialAnimation {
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
            }

            NumberAnimation {
                target: pulseTint
                property: "opacity"
                from: 0.22
                to: 0.0
                duration: 210
                easing.type: Easing.OutQuad
            }

            NumberAnimation {
                target: pulseWave
                property: "y"
                from: -pulseWave.height
                to: boardFrame.height
                duration: 210
                easing.type: Easing.InQuad
            }

            SequentialAnimation {
                PropertyAction {
                    target: pulseWave
                    property: "opacity"
                    value: 0.95
                }
                PauseAnimation {
                    duration: 120
                }
                NumberAnimation {
                    target: pulseWave
                    property: "opacity"
                    to: 0.0
                    duration: 90
                    easing.type: Easing.OutQuad
                }
            }
        }

        // Single GPU-tiled 1x image rendering all 200 empty-cell CRT pips
        Image {
            id: wellDotGrid

            objectName: "wellDotGrid"
            x: 4
            y: 4
            width: root.engine.columns * root.cellSize
            height: root.engine.rows * root.cellSize
            source: "image://blocks/dot"
            sourceSize: Qt.size(Math.max(1, root.cellSize), Math.max(1, root.cellSize))
            fillMode: Image.Tile
            asynchronous: false
            smooth: false
            mipmap: false
            cache: true
        }

        Grid {
            x: 4
            y: 4
            columns: root.engine.columns
            rows: root.engine.rows
            width: root.engine.columns * root.cellSize
            height: root.engine.rows * root.cellSize

            Repeater {
                model: root.engine.boardModel

                delegate: BlockCell {
                    required pieceType
                    required isGhost
                    required isClearing

                    width: root.cellSize
                    height: root.cellSize
                }
            }
        }

        // Brief interior magenta tint flash during Gravity Pulse
        Rectangle {
            id: pulseTint

            anchors.fill: parent
            color: Style.neonMagenta
            opacity: 0
            visible: opacity > 0
        }

        // Downward neon gravity shockwave bar sweeping top-to-bottom on Pulse
        Rectangle {
            id: pulseWave

            objectName: "pulseWave"
            x: 2
            y: -height
            width: parent.width - 4
            height: 44
            opacity: 0
            visible: opacity > 0
            gradient: Gradient {
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop { position: 0.72; color: Qt.alpha(Style.neonMagenta, 0.42) }
                GradientStop { position: 0.94; color: Qt.alpha(Style.neonCyan, 0.55) }
                GradientStop { position: 1.0; color: Qt.alpha("#FFFFFF", 0.85) }
            }
        }

        // Floating score/level callout banner
        Rectangle {
            id: calloutBox

            objectName: "calloutBox"
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.38
            width: Math.min(boardFrame.width - 16, calloutLabel.implicitWidth + 22)
            height: 30
            opacity: 0
            visible: opacity > 0
            color: Qt.alpha(Style.bgTop, 0.92)
            border.width: 2
            border.color: calloutLabel.color

            Text {
                anchors.centerIn: parent
                anchors.horizontalCenterOffset: 2
                anchors.verticalCenterOffset: 2
                width: Math.max(0, parent.width - 12)
                horizontalAlignment: Text.AlignHCenter
                text: calloutLabel.text
                font: calloutLabel.font
                color: Style.neonMagenta
                opacity: 0.8
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 6
            }

            Text {
                id: calloutLabel

                objectName: "calloutLabel"
                anchors.centerIn: parent
                width: Math.max(0, parent.width - 12)
                horizontalAlignment: Text.AlignHCenter
                color: Style.neonYellow
                font.family: Style.fontDisplay
                font.pixelSize: 10
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 6
            }
        }

        ParallelAnimation {
            id: calloutAnim

            SequentialAnimation {
                NumberAnimation {
                    target: calloutBox
                    property: "opacity"
                    from: 0.0
                    to: 1.0
                    duration: 70
                }
                PauseAnimation {
                    duration: 560
                }
                NumberAnimation {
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
                dropBounceAnim.restart()
            }
        }

        function onPulseTriggered(cascadeLines: int): void {
            dropBounceAnim.stop()
            pulseSlamAnim.restart()
            if (cascadeLines === 0) {
                root.showCallout(qsTr("PULSE DROP!"), Style.neonMagenta)
            }
        }

        function onLinesCleared(count: int, combo: int, fromPulse: bool): void {
            let label = qsTr("CLEAR!")
            let tone = Style.neonCyan

            if (fromPulse) {
                label = count > 4
                    ? qsTr("MEGA x%1!").arg(count)
                    : qsTr("CASCADE x%1!").arg(count)
                tone = Style.neonMagenta
            } else if (count === 4) {
                label = qsTr("KUBEDROP!")
                tone = Style.neonYellow
            } else if (count === 3) {
                label = qsTr("TRIPLE!")
                tone = Style.neonLime
            } else if (count === 2) {
                label = qsTr("DOUBLE!")
                tone = Style.neonCyan
            }

            if (combo > 0) {
                // combo 1 is the 2nd consecutive clear -> display "x2".
                label += " x" + (combo + 1)
            }
            root.showCallout(label, tone)
        }

        function onLevelUp(newLevel: int): void {
            root.showCallout(qsTr("LEVEL %1!").arg(newLevel), Style.neonYellow)
        }
    }
}
