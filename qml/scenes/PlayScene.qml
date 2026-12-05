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

    // Full-screen background
    Rectangle {
        anchors.fill: root.gameWindowAnchorItem
        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.bgTop }
            GradientStop { position: 1.0; color: Theme.bgBottom }
        }
    }

    // Touch gesture layer (continuous horizontal drag, soft drop, flick hard drop, tap rotate)
    MouseArea {
        id: gestureArea

        property real pressX: 0
        property real pressY: 0
        property real anchorX: 0
        property real anchorY: 0
        property double pressTime: 0
        property bool didDrag: false

        readonly property real horizontalStep: boardView.cellSize
        readonly property real verticalStep: 26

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
            if (totalDy >= 56 && Math.abs(totalDy) > Math.abs(totalDx) * 1.4 && elapsed <= 240) {
                root.engine.hardDrop()
                return
            }

            // Short stationary tap rotates clockwise.
            if (!didDrag && Math.abs(totalDx) < 14 && Math.abs(totalDy) < 14 && elapsed < 280) {
                root.engine.rotateClockwise()
            }
        }
    }

    // Top bar
    Item {
        id: topBar

        anchors.top: parent.top
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        height: 36

        ActionButton {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            compact: true
            width: 56
            text: qsTr("MENU")
            fontSize: 11
            onClicked: root.menuRequested()
        }

        Rectangle {
            anchors.centerIn: parent
            width: modeBadgeText.implicitWidth + 24
            height: 28
            radius: 14
            color: Theme.surface
            border.width: 1
            border.color: Theme.surfaceBorder

            Text {
                id: modeBadgeText

                anchors.centerIn: parent
                text: root.engine.mode === Engine.Sprint40
                    ? qsTr("SPRINT  %1").arg(Theme.formatTime(root.engine.elapsedMs))
                    : qsTr("ENDLESS")
                color: root.engine.mode === Engine.Sprint40 ? Theme.success : Theme.accent
                font.pixelSize: 11
                font.bold: true
                font.letterSpacing: 0.9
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
                width: 36
                text: root.engine.state === Engine.Paused ? "▶" : "❚❚"
                fontSize: 12
                onClicked: root.engine.togglePause()
            }
        }
    }

    // HUD strip: Hold | Stats | Next
    Item {
        id: hudRow

        anchors.top: topBar.bottom
        anchors.topMargin: 6
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        height: 70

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

        Rectangle {
            anchors.left: holdCard.right
            anchors.right: nextCard.left
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            height: 70
            radius: Theme.radiusMedium
            color: Theme.surface
            border.width: 1
            border.color: Theme.surfaceBorder

            Row {
                anchors.fill: parent
                anchors.margins: 8

                Column {
                    width: parent.width * 0.44
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("SCORE")
                        color: Theme.textMuted
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 0.8
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.engine.score
                        color: Theme.textPrimary
                        font.pixelSize: 16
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
                        color: Theme.textMuted
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 0.8
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.engine.level
                        color: Theme.accentWarm
                        font.pixelSize: 16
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
                        color: Theme.textMuted
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 0.8
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.engine.mode === Engine.Sprint40
                            ? root.engine.remainingLines
                            : root.engine.lines
                        color: root.engine.mode === Engine.Sprint40 ? Theme.success : Theme.accent
                        font.pixelSize: 16
                        font.bold: true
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

    // Centered 10x20 playing field
    BoardView {
        id: boardView

        engine: root.engine
        cellSize: 24
        anchors.top: hudRow.bottom
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
    }

    // Subtle adaptive controls hint
    Text {
        anchors.top: boardView.bottom
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.desktopHints
            ? qsTr("← → Move · ↑/Z Rotate · ↓ Soft · Space Drop · C Hold · P Pause")
            : qsTr("Drag Move · Tap Rotate · Flick ↓ Drop · Tap HOLD")
        color: Theme.textMuted
        font.pixelSize: 10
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
            }
        }
    }
}
