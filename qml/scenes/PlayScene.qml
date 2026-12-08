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

    onActiveFocusChanged: {
        if (!activeFocus) {
            keyboardController.resetInputState()
        }
    }

    Behavior on opacity {
        NumberAnimation {
            duration: 220
            easing.type: Easing.OutQuad
        }
    }

    // Touch gesture surface isolated to the playfield band (never intercepts HUD/PULSE taps)
    PlayTouchController {
        id: touchController

        engine: root.engine
        cellSize: boardView.cellSize
        anchors.left: root.gameWindowAnchorItem.left
        anchors.right: root.gameWindowAnchorItem.right
        anchors.top: hudRow.bottom
        anchors.bottom: pulseDeck.top
    }

    // Top bar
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
            objectName: "menuButton"
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            compact: true
            width: 56
            accentColor: Style.panelBorder
            textColor: Style.textSecondary
            text: qsTr("MENU")
            onClicked: {
                if (root.engine.state === Engine.Playing || root.engine.state === Engine.LineClearing) {
                    root.engine.setPaused(true)
                } else {
                    root.menuRequested()
                }
            }
        }

        // Mode indicator and Sprint stopwatch
        Rectangle {
            anchors.centerIn: parent
            width: Math.min(156, modeRow.implicitWidth + 18)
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
                    id: modeLabel

                    width: Math.min(implicitWidth, 126)
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.isSprint
                        ? qsTr("40L %1").arg(Style.formatTime(root.engine.elapsedMs))
                        : qsTr("ENDLESS")
                    color: root.modeAccent
                    font.family: Style.fontPixel
                    font.pixelSize: 10
                    font.bold: true
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 6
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

    // HUD row: HOLD | score/level/lines | NEXT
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

        // Score, level, and line readouts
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
                    value: String(root.isSprint
                        ? Math.max(0, root.engine.sprintTargetLines - root.engine.lines)
                        : root.engine.lines)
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

    // 10x20 playfield
    BoardView {
        id: boardView

        engine: root.engine
        cellSize: 21
        anchors.top: hudRow.bottom
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
    }

    // Gravity Pulse meter and trigger button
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

        // 4 charge segments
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
                        color: lit
                            ? (root.engine.pulseReady ? Style.neonMagenta : Style.neonCyan)
                            : Style.wellBg
                        border.width: 1
                        border.color: lit ? "#FFFFFF" : Style.panelBorder
                    }
                }
            }
        }

        // Pulse trigger button
        ActionButton {
            anchors.right: parent.right
            anchors.rightMargin: 7
            anchors.verticalCenter: parent.verticalCenter
            compact: true
            width: 98
            active: root.engine.pulseAvailable
            accentColor: Style.neonMagenta
            fillColor: Style.fillMagenta
            textColor: Style.textPrimary
            text: !root.engine.pulseReady
                  ? qsTr("%1 / %2").arg(root.engine.pulseCharge).arg(root.engine.pulseTarget)
                : (!root.engine.pulseAvailable && root.engine.state === Engine.Playing)
                  ? qsTr("NO GAPS")
                : root.desktopHints
                  ? qsTr("PULSE [E]")
                : qsTr("FIRE!")
            onClicked: root.engine.triggerPulse()
        }
    }

    // Control hint footer
    Text {
        objectName: "controlHintFooter"
        anchors.top: pulseDeck.bottom
        anchors.topMargin: 7
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 16
        horizontalAlignment: Text.AlignHCenter
        text: root.desktopHints
            ? qsTr("A/D MOVE · W/Z ROT · SPACE DROP · C HOLD · E PULSE")
            : qsTr("DRAG MOVE · TAP L/R ROT · FLICK DN/UP · TAP HOLD")
        color: Style.textMuted
        font.family: Style.fontPixel
        font.pixelSize: 8
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 6
    }

    // Modal overlay for Paused / Over / Victory covering full window including safe-area margins
    StatusOverlay {
        z: 100
        anchors.fill: root.fullWindowAnchorItem
        engine: root.engine
        newRecord: root.newRecord
        onResumeRequested: root.engine.setPaused(false)
        onRestartRequested: root.engine.restart()
        onMenuRequested: root.menuRequested()
    }

    PlayKeyboardController {
        id: keyboardController

        engine: root.engine
        onMenuRequested: root.menuRequested()
        onSoundToggled: root.soundToggled()
    }
}
