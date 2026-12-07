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

    readonly property bool isSprint: engine.mode === Engine.Sprint40
    readonly property color modeAccent: isSprint ? Style.neonLime : Style.neonCyan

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

    // Touch gesture surface isolated to the playfield band (never intercepts HUD/PULSE taps)
    MouseArea {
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
            pressX = anchorX = mouse.x
            pressY = anchorY = mouse.y
            pressTime = Date.now()
            didDrag = false
        }

        onPositionChanged: mouse => {
            if (!pressed || root.engine.state !== Engine.Playing) {
                return
            }

            while (mouse.x - anchorX >= horizontalStep) {
                root.engine.moveRight()
                anchorX += horizontalStep
                didDrag = true
            }
            while (mouse.x - anchorX <= -horizontalStep) {
                root.engine.moveLeft()
                anchorX -= horizontalStep
                didDrag = true
            }

            if (Date.now() - pressTime >= 160) {
                while (mouse.y - anchorY >= verticalStep) {
                    root.engine.softDrop()
                    anchorY += verticalStep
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
            const verticalDominant = Math.abs(totalDy) > Math.abs(totalDx) * 1.4

            // Quick vertical flick triggers hard drop (down) or Gravity Pulse (up).
            if (verticalDominant && totalDy >= 54 && elapsed <= 240) {
                root.engine.hardDrop()
            } else if (verticalDominant && totalDy <= -54 && elapsed <= 260) {
                root.engine.triggerPulse()
            } else if (!didDrag && Math.abs(totalDx) < 14 && Math.abs(totalDy) < 14 && elapsed < 280) {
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
            accentColor: Style.panelBorder
            textColor: Style.textSecondary
            text: qsTr("MENU")
            onClicked: root.menuRequested()
        }

        // Neon mode & Sprint stopwatch display
        Rectangle {
            anchors.centerIn: parent
            width: modeRow.implicitWidth + 18
            height: 26
            color: Style.wellBg
            border.width: 2
            border.color: root.modeAccent

            Row {
                id: modeRow

                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    width: 6
                    height: 6
                    anchors.verticalCenter: parent.verticalCenter
                    color: root.modeAccent
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.isSprint
                        ? qsTr("40L %1").arg(Style.formatTime(root.engine.elapsedMs))
                        : qsTr("ENDLESS")
                    color: root.modeAccent
                    font.family: Style.fontPixel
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
                accentColor: root.soundEnabled ? Style.neonCyan : Style.panelBorder
                textColor: root.soundEnabled ? Style.neonCyan : Style.textMuted
                text: root.soundEnabled ? qsTr("SFX") : qsTr("OFF")
                onClicked: root.soundToggled()
            }

            ActionButton {
                compact: true
                width: 34
                accentColor: Style.neonYellow
                textColor: Style.neonYellow
                text: root.engine.state === Engine.Paused ? ">" : "||"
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
            color: Style.wellBg
            border.width: 2
            border.color: Style.panelBorder

            Row {
                anchors.fill: parent
                anchors.margins: 6

                StatReadout {
                    width: parent.width * 0.46
                    anchors.verticalCenter: parent.verticalCenter
                    label: qsTr("SCORE")
                    value: String(root.engine.score)
                    valueColor: Style.neonYellow
                }

                StatReadout {
                    width: parent.width * 0.24
                    anchors.verticalCenter: parent.verticalCenter
                    label: qsTr("LVL")
                    value: String(root.engine.level)
                    valueColor: Style.neonCyan
                }

                StatReadout {
                    width: parent.width * 0.30
                    anchors.verticalCenter: parent.verticalCenter
                    label: root.isSprint ? qsTr("LEFT") : qsTr("LINES")
                    value: String(root.isSprint ? root.engine.remainingLines : root.engine.lines)
                    valueColor: root.isSprint ? Style.neonLime : Style.neonMagenta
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
        color: Style.panelBg
        border.width: 2
        border.color: root.engine.pulseAvailable ? Style.neonMagenta : Style.panelBorder

        // Left: 4 segmented neon energy bars
        Column {
            anchors.left: parent.left
            anchors.leftMargin: 9
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Text {
                text: qsTr("GRAVITY PULSE")
                color: root.engine.pulseReady ? Style.neonMagenta : Style.textMuted
                font.family: Style.fontPixel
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
                        color: !lit ? Style.wellBg : (root.engine.pulseReady ? Style.neonMagenta : Style.neonCyan)
                        border.width: 1
                        border.color: lit ? "#FFFFFF" : Style.panelBorder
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
            active: root.engine.pulseAvailable
            accentColor: Style.neonMagenta
            fillColor: "#3D0A33"
            textColor: Style.textPrimary
            text: root.engine.pulseAvailable
                ? (root.desktopHints ? qsTr("PULSE [E]") : qsTr("FIRE!"))
                : (root.engine.pulseReady
                    ? qsTr("NO GAPS")
                    : qsTr("%1 / %2").arg(root.engine.pulseCharge).arg(root.engine.pulseTarget))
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
        color: Style.textMuted
        font.family: Style.fontPixel
        font.pixelSize: 8
    }

    // Modal overlay for Paused / Over / Victory
    StatusOverlay {
        z: 100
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

            const state = root.engine.state
            const canPause = state === Engine.Playing
                || state === Engine.LineClearing
                || state === Engine.Paused

            if (!event.isAutoRepeat) {
                if (event.key === Qt.Key_Escape && (state === Engine.Over || state === Engine.Victory)) {
                    event.accepted = true
                    root.menuRequested()
                    return
                }
                if ((event.key === Qt.Key_P || event.key === Qt.Key_Escape) && canPause) {
                    event.accepted = true
                    root.engine.togglePause()
                    return
                }
            }

            if (state !== Engine.Playing) {
                return
            }

            // Repeatable movement keys
            switch (event.key) {
            case Qt.Key_Left:
            case Qt.Key_A:
                root.engine.moveLeft()
                event.accepted = true
                return
            case Qt.Key_Right:
            case Qt.Key_D:
                root.engine.moveRight()
                event.accepted = true
                return
            case Qt.Key_Down:
            case Qt.Key_S:
                root.engine.softDrop()
                event.accepted = true
                return
            }

            if (event.isAutoRepeat) {
                return
            }

            // One-shot action keys
            switch (event.key) {
            case Qt.Key_Up:
            case Qt.Key_W:
            case Qt.Key_X:
                root.engine.rotateClockwise()
                event.accepted = true
                break
            case Qt.Key_Z:
                root.engine.rotateCounterClockwise()
                event.accepted = true
                break
            case Qt.Key_Space:
                root.engine.hardDrop()
                event.accepted = true
                break
            case Qt.Key_C:
            case Qt.Key_Shift:
                root.engine.hold()
                event.accepted = true
                break
            case Qt.Key_E:
            case Qt.Key_Return:
            case Qt.Key_Enter:
                root.engine.triggerPulse()
                event.accepted = true
                break
            }
        }
    }
}
