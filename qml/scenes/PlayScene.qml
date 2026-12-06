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

    // Retro CRT arcade backdrop
    ArcadeBackdrop {
        anchors.fill: root.gameWindowAnchorItem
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

        anchors.left: root.gameWindowAnchorItem.left
        anchors.right: root.gameWindowAnchorItem.right
        anchors.top: hudRow.bottom
        anchors.bottom: pulseDeck.top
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

    // Top arcade cabinet header bar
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
            accentColor: Theme.panelBorder
            textColor: Theme.textSecondary
            text: qsTr("MENU")
            fontSize: 10
            onClicked: root.menuRequested()
        }

        // Neon mode & Sprint stopwatch display
        Rectangle {
            anchors.centerIn: parent
            width: modeRow.implicitWidth + 18
            height: 26
            color: Theme.wellBg
            border.width: 2
            border.color: root.engine.mode === Engine.Sprint40 ? Theme.neonLime : Theme.neonCyan

            Row {
                id: modeRow

                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    width: 6
                    height: 6
                    anchors.verticalCenter: parent.verticalCenter
                    color: root.engine.mode === Engine.Sprint40 ? Theme.neonLime : Theme.neonCyan
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.engine.mode === Engine.Sprint40
                        ? qsTr("40L %1").arg(Theme.formatTime(root.engine.elapsedMs))
                        : qsTr("ENDLESS")
                    color: root.engine.mode === Engine.Sprint40 ? Theme.neonLime : Theme.neonCyan
                    font.family: Theme.fontPixel
                    font.pixelSize: 10
                    font.bold: true
                }
            }
        }

        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6

            ActionButton {
                compact: true
                width: 44
                accentColor: root.soundEnabled ? Theme.neonCyan : Theme.panelBorder
                textColor: root.soundEnabled ? Theme.neonCyan : Theme.textMuted
                text: root.soundEnabled ? qsTr("SFX") : qsTr("OFF")
                fontSize: 10
                onClicked: root.soundToggled()
            }

            ActionButton {
                compact: true
                width: 34
                accentColor: Theme.neonYellow
                textColor: Theme.neonYellow
                text: root.engine.state === Engine.Paused ? ">" : "||"
                fontSize: 10
                onClicked: root.engine.togglePause()
            }
        }
    }

    // HUD strip: HOLD | Arcade Telemetry | NEXT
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

        // Pixel arcade telemetry scoreboard
        Rectangle {
            anchors.left: holdCard.right
            anchors.right: nextCard.left
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            height: 66
            color: Theme.wellBg
            border.width: 2
            border.color: Theme.panelBorder

            Row {
                anchors.fill: parent
                anchors.margins: 6

                Column {
                    width: parent.width * 0.46
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("SCORE")
                        color: Theme.textMuted
                        font.family: Theme.fontPixel
                        font.pixelSize: 9
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.engine.score
                        color: Theme.neonYellow
                        font.family: Theme.fontDisplay
                        font.pixelSize: 10
                    }
                }

                Column {
                    width: parent.width * 0.24
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("LVL")
                        color: Theme.textMuted
                        font.family: Theme.fontPixel
                        font.pixelSize: 9
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.engine.level
                        color: Theme.neonCyan
                        font.family: Theme.fontDisplay
                        font.pixelSize: 10
                    }
                }

                Column {
                    width: parent.width * 0.30
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.engine.mode === Engine.Sprint40 ? qsTr("LEFT") : qsTr("LINES")
                        color: Theme.textMuted
                        font.family: Theme.fontPixel
                        font.pixelSize: 9
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.engine.mode === Engine.Sprint40
                            ? root.engine.remainingLines
                            : root.engine.lines
                        color: root.engine.mode === Engine.Sprint40 ? Theme.neonLime : Theme.neonMagenta
                        font.family: Theme.fontDisplay
                        font.pixelSize: 10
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

    // Centered 10x20 neon-bezeled playfield
    BoardView {
        id: boardView

        engine: root.engine
        cellSize: 21
        anchors.top: hudRow.bottom
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
    }

    // Neon Gravity Pulse Energy Bar & Trigger Deck
    Rectangle {
        id: pulseDeck

        anchors.top: boardView.bottom
        anchors.topMargin: 6
        anchors.horizontalCenter: parent.horizontalCenter
        width: boardView.frameWidth
        height: 44
        color: Theme.panelBg
        border.width: 2
        border.color: root.engine.pulseAvailable ? Theme.neonMagenta : Theme.panelBorder

        // Left: 4 segmented neon energy bars
        Column {
            anchors.left: parent.left
            anchors.leftMargin: 9
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Text {
                text: qsTr("GRAVITY PULSE")
                color: root.engine.pulseReady ? Theme.neonMagenta : Theme.textMuted
                font.family: Theme.fontPixel
                font.pixelSize: 9
                font.bold: true
            }

            Row {
                spacing: 4

                Repeater {
                    model: root.engine.pulseTarget

                    delegate: Rectangle {
                        required property int index

                        readonly property bool lit: index < root.engine.pulseCharge

                        width: 19
                        height: 9
                        color: {
                            if (!lit) {
                                return Theme.wellBg
                            }
                            return root.engine.pulseReady ? Theme.neonMagenta : Theme.neonCyan
                        }
                        border.width: 1
                        border.color: lit ? "#FFFFFF" : Theme.panelBorder
                    }
                }
            }
        }

        // Right: Neon Magenta PULSE trigger button
        ActionButton {
            anchors.right: parent.right
            anchors.rightMargin: 7
            anchors.verticalCenter: parent.verticalCenter
            compact: true
            width: 98
            height: 32
            fontSize: 10
            active: root.engine.pulseAvailable
            accentColor: root.engine.pulseAvailable ? Theme.neonMagenta : Theme.panelBorder
            fillColor: root.engine.pulseAvailable ? "#3D0A33" : Theme.panelInset
            textColor: root.engine.pulseAvailable ? Theme.textPrimary : Theme.textMuted
            text: {
                if (root.engine.pulseAvailable) {
                    return root.desktopHints ? qsTr("PULSE [E]") : qsTr("FIRE!")
                }
                if (root.engine.pulseReady) {
                    return qsTr("NO GAPS")
                }
                return qsTr("%1 / %2").arg(root.engine.pulseCharge).arg(root.engine.pulseTarget)
            }
            onClicked: root.engine.triggerPulse()
        }
    }

    // Bottom subtle pixel control hint
    Text {
        anchors.top: pulseDeck.bottom
        anchors.topMargin: 7
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.desktopHints
            ? qsTr("A/D MOVE · W/Z ROT · SPACE DROP · C HOLD · E PULSE")
            : qsTr("DRAG MOVE · TAP ROT · FLICK DN DROP · UP PULSE")
        color: Theme.textMuted
        font.family: Theme.fontPixel
        font.pixelSize: 8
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
            // Leave Ctrl/Alt system & Felgo resolution shortcuts (e.g. Ctrl+1..8, Ctrl+Q) untouched.
            if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier)) {
                return
            }

            if (event.key === Qt.Key_Escape && !event.isAutoRepeat) {
                if (root.engine.state === Engine.Over || root.engine.state === Engine.Victory) {
                    event.accepted = true
                    root.menuRequested()
                    return
                }
                if (root.engine.state === Engine.Playing
                    || root.engine.state === Engine.LineClearing
                    || root.engine.state === Engine.Paused) {
                    event.accepted = true
                    root.engine.togglePause()
                    return
                }
            }

            if (event.key === Qt.Key_P && !event.isAutoRepeat) {
                if (root.engine.state === Engine.Playing
                    || root.engine.state === Engine.LineClearing
                    || root.engine.state === Engine.Paused) {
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
