pragma ComponentBehavior: Bound
import Felgo
import QtQuick
import KubeDrop
import KubeDropUI

Scene {
    id: root

    required property Engine engine
    property bool soundEnabled: true
    property bool desktopHints: false
    property bool newRecord: false

    signal menuRequested
    signal soundToggled

    width: 360
    height: 640
    opacity: 0
    visible: opacity > 0

    Keys.forwardTo: [keyboardController]

    Behavior on opacity {
        NumberAnimation {
            duration: 220
            easing.type: Easing.OutQuad
        }
    }

    // Matte warm cream hardware casing
    Rectangle {
        anchors.fill: root.gameWindowAnchorItem
        color: Theme.chassis
    }

    // Touch gesture surface (drag slide, slow drag soft-drop, flick down hard-drop, flick up PULSE, tap rotate)
    MouseArea {
        id: gestureArea

        property real pressX: 0
        property real pressY: 0
        property real anchorX: 0
        property real anchorY: 0
        property double pressTime: 0
        property bool didDrag: false

        readonly property real horizontalStep: boardView.cellSize
        readonly property real verticalStep: 25

        anchors.fill: root.gameWindowAnchorItem
        enabled: root.engine.state === Engine.Playing

        onPressed: mouse => {
            pressX = mouse.x
            pressY = mouse.y
            anchorX = mouse.x
            anchorY = mouse.y
            pressTime = Date.now()
            didDrag = false
        }

        onPositionChanged: mouse => {
            if (!pressed || root.engine.state !== Engine.Playing) {
                return
            }

            let dx = mouse.x - anchorX
            while (dx >= horizontalStep) {
                root.engine.moveRight()
                anchorX += horizontalStep
                dx = mouse.x - anchorX
                didDrag = true
            }
            while (dx <= -horizontalStep) {
                root.engine.moveLeft()
                anchorX -= horizontalStep
                dx = mouse.x - anchorX
                didDrag = true
            }

            const elapsed = Date.now() - pressTime
            if (elapsed >= 160) {
                let dy = mouse.y - anchorY
                while (dy >= verticalStep) {
                    root.engine.softDrop()
                    anchorY += verticalStep
                    dy = mouse.y - anchorY
                    didDrag = true
                }
            }
        }

        onReleased: mouse => {
            if (root.engine.state !== Engine.Playing) {
                return
            }

            const totalDx = mouse.x - pressX
            const totalDy = mouse.y - pressY
            const elapsed = Date.now() - pressTime

            // Quick downward flick triggers hard drop.
            if (totalDy >= 54 && Math.abs(totalDy) > Math.abs(totalDx) * 1.4 && elapsed <= 240) {
                root.engine.hardDrop()
                return
            }

            // Quick upward flick triggers Gravity Pulse when available.
            if (totalDy <= -54 && Math.abs(totalDy) > Math.abs(totalDx) * 1.4 && elapsed <= 260) {
                root.engine.triggerPulse()
                return
            }

            // Short stationary tap rotates clockwise.
            if (!didDrag && Math.abs(totalDx) < 14 && Math.abs(totalDy) < 14 && elapsed < 280) {
                root.engine.rotateClockwise()
            }
        }
    }

    // Top console control bar
    Item {
        id: topBar

        anchors.top: parent.top
        anchors.topMargin: 6
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        height: 34

        ActionButton {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            compact: true
            width: 56
            text: qsTr("MENU")
            fontSize: 10
            onClicked: root.menuRequested()
        }

        // Recessed LCD mode & stopwatch pill
        Rectangle {
            anchors.centerIn: parent
            width: modeRow.implicitWidth + 20
            height: 26
            radius: 13
            color: Theme.screen
            border.width: 2
            border.color: Theme.ink

            Row {
                id: modeRow

                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    width: 6
                    height: 6
                    radius: 3
                    anchors.verticalCenter: parent.verticalCenter
                    color: root.engine.mode === Engine.Sprint40 ? Theme.sage : Theme.mustard
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.engine.mode === Engine.Sprint40
                        ? qsTr("SPRINT  %1").arg(Theme.formatTime(root.engine.elapsedMs))
                        : qsTr("ENDLESS")
                    color: Theme.screenText
                    font.pixelSize: 10
                    font.bold: true
                    font.letterSpacing: 1.0
                }
            }
        }

        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6

            ActionButton {
                compact: true
                width: 42
                text: root.soundEnabled ? qsTr("SFX") : qsTr("OFF")
                fontSize: 10
                onClicked: root.soundToggled()
            }

            ActionButton {
                compact: true
                width: 34
                text: root.engine.state === Engine.Paused ? "▶" : "❚❚"
                fontSize: 11
                onClicked: root.engine.togglePause()
            }
        }
    }

    // HUD strip: HOLD cartridge | Recessed LCD Telemetry | NEXT cartridge
    Item {
        id: hudRow

        anchors.top: topBar.bottom
        anchors.topMargin: 6
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        height: 68

        PiecePreview {
            id: holdCard

            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            title: qsTr("HOLD")
            pieceType: root.engine.holdPiece
            dimmed: !root.engine.canHold
            interactive: root.engine.state === Engine.Playing && root.engine.canHold
            onClicked: root.engine.hold()
        }

        // Recessed dark LCD telemetry screen
        Item {
            anchors.left: holdCard.right
            anchors.right: nextCard.left
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            height: 66

            Rectangle {
                x: 2
                y: 2
                width: parent.width - 2
                height: parent.height - 2
                radius: Theme.radiusMedium
                color: Theme.ink
            }

            Rectangle {
                width: parent.width - 2
                height: parent.height - 2
                radius: Theme.radiusMedium
                color: Theme.screen
                border.width: 2
                border.color: Theme.ink

                Row {
                    anchors.fill: parent
                    anchors.margins: 6

                    Column {
                        width: parent.width * 0.44
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTr("SCORE")
                            color: Theme.screenMuted
                            font.pixelSize: 9
                            font.bold: true
                            font.letterSpacing: 0.8
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.engine.score
                            color: Theme.screenText
                            font.pixelSize: 15
                            font.bold: true
                        }
                    }

                    Column {
                        width: parent.width * 0.26
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTr("LVL")
                            color: Theme.screenMuted
                            font.pixelSize: 9
                            font.bold: true
                            font.letterSpacing: 0.8
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.engine.level
                            color: Theme.mustard
                            font.pixelSize: 15
                            font.bold: true
                        }
                    }

                    Column {
                        width: parent.width * 0.30
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.engine.mode === Engine.Sprint40 ? qsTr("LEFT") : qsTr("LINES")
                            color: Theme.screenMuted
                            font.pixelSize: 9
                            font.bold: true
                            font.letterSpacing: 0.8
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.engine.mode === Engine.Sprint40
                                ? root.engine.remainingLines
                                : root.engine.lines
                            color: root.engine.mode === Engine.Sprint40 ? Theme.sage : Theme.vermilion
                            font.pixelSize: 15
                            font.bold: true
                        }
                    }
                }
            }
        }

        PiecePreview {
            id: nextCard

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            title: qsTr("NEXT")
            pieceType: root.engine.nextPiece
        }
    }

    // Centered 10x20 recessed playfield
    BoardView {
        id: boardView

        engine: root.engine
        cellSize: 22
        anchors.top: hudRow.bottom
        anchors.topMargin: 6
        anchors.horizontalCenter: parent.horizontalCenter
    }

    // Tactile Gravity Pulse control deck aligned cleanly under the playfield
    Rectangle {
        id: pulseDeck

        anchors.top: boardView.bottom
        anchors.topMargin: 6
        anchors.horizontalCenter: parent.horizontalCenter
        width: boardView.frameWidth
        height: 44
        radius: Theme.radiusMedium
        color: Theme.chassisInset
        border.width: 2
        border.color: Theme.ink

        // Left: 4-pip LED charge meter
        Column {
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Text {
                text: qsTr("GRAVITY PULSE")
                color: root.engine.pulseReady ? Theme.vermilion : Theme.inkSoft
                font.pixelSize: 8
                font.bold: true
                font.letterSpacing: 1.0
            }

            Row {
                spacing: 5

                Repeater {
                    model: root.engine.pulseTarget

                    delegate: Rectangle {
                        required property int index

                        readonly property bool lit: index < root.engine.pulseCharge

                        width: 18
                        height: 9
                        radius: 4.5
                        color: {
                            if (!lit) {
                                return Theme.screen
                            }
                            return root.engine.pulseReady ? Theme.vermilion : Theme.mustard
                        }
                        border.width: 1.5
                        border.color: Theme.ink
                    }
                }
            }
        }

        // Right: Physical Vermilion PULSE trigger keycap
        ActionButton {
            id: pulseButton

            anchors.right: parent.right
            anchors.rightMargin: 7
            anchors.verticalCenter: parent.verticalCenter
            compact: true
            width: 98
            height: 32
            fontSize: 10
            active: root.engine.pulseAvailable
            fillColor: root.engine.pulseAvailable ? Theme.vermilion : Theme.chassisLight
            textColor: root.engine.pulseAvailable ? Theme.chassisLight : Theme.inkSoft
            text: {
                if (root.engine.pulseAvailable) {
                    return root.desktopHints ? qsTr("PULSE [E]") : qsTr("FIRE PULSE")
                }
                if (root.engine.pulseReady) {
                    return qsTr("NO GAPS")
                }
                return qsTr("%1 / %2").arg(root.engine.pulseCharge).arg(root.engine.pulseTarget)
            }
            onClicked: root.engine.triggerPulse()
        }
    }

    // Bottom subtle adaptive control legend
    Text {
        anchors.top: pulseDeck.bottom
        anchors.topMargin: 5
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.desktopHints
            ? qsTr("←→ Move · ↑/Z Rot · ↓ Soft · Space Drop · C Hold · E Pulse · P Pause")
            : qsTr("Drag Move · Tap Rotate · Flick ↓ Drop · Flick ↑ Pulse · Tap HOLD")
        color: Theme.inkSoft
        font.pixelSize: 9
    }

    // Modal overlay for Paused / Over / Victory
    StatusOverlay {
        anchors.fill: root.gameWindowAnchorItem
        engine: root.engine
        newRecord: root.newRecord
        onResumeRequested: root.engine.setPaused(false)
        onRestartRequested: root.engine.restart()
        onMenuRequested: root.menuRequested()
    }

    // Desktop keyboard input controller
    Item {
        id: keyboardController

        Keys.onPressed: event => {
            if (event.key === Qt.Key_P || event.key === Qt.Key_Escape) {
                if (!event.isAutoRepeat) {
                    event.accepted = true
                    root.engine.togglePause()
                }
                return
            }

            if (root.engine.state !== Engine.Playing) {
                return
            }

            switch (event.key) {
            case Qt.Key_Left:
            case Qt.Key_A:
                event.accepted = true
                root.engine.moveLeft()
                break
            case Qt.Key_Right:
            case Qt.Key_D:
                event.accepted = true
                root.engine.moveRight()
                break
            case Qt.Key_Down:
            case Qt.Key_S:
                event.accepted = true
                root.engine.softDrop()
                break
            case Qt.Key_Up:
            case Qt.Key_W:
            case Qt.Key_X:
                if (!event.isAutoRepeat) {
                    event.accepted = true
                    root.engine.rotateClockwise()
                }
                break
            case Qt.Key_Z:
            case Qt.Key_Control:
                if (!event.isAutoRepeat) {
                    event.accepted = true
                    root.engine.rotateCounterClockwise()
                }
                break
            case Qt.Key_Space:
                if (!event.isAutoRepeat) {
                    event.accepted = true
                    root.engine.hardDrop()
                }
                break
            case Qt.Key_C:
            case Qt.Key_Shift:
                if (!event.isAutoRepeat) {
                    event.accepted = true
                    root.engine.hold()
                }
                break
            case Qt.Key_E:
            case Qt.Key_Return:
            case Qt.Key_Enter:
                if (!event.isAutoRepeat) {
                    event.accepted = true
                    root.engine.triggerPulse()
                }
                break
            }
        }
    }
}
