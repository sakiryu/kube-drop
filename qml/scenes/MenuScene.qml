pragma ComponentBehavior: Bound
import Felgo
import QtQuick
import KubeDrop
import KubeDropUI

Scene {
    id: root

    property int selectedMode: Engine.Endless
    property int bestEndlessScore: 0
    property int bestEndlessLines: 0
    property int bestSprintMs: 0
    property bool soundEnabled: true
    property bool desktopHints: false

    signal startRequested(int mode)
    signal soundToggled

    readonly property bool isEndless: selectedMode === Engine.Endless

    width: 360
    height: 640
    opacity: 0
    visible: opacity > 0

    Keys.forwardTo: [menuKeyboard]

    Behavior on opacity {
        NumberAnimation {
            duration: 220
            easing.type: Easing.OutQuad
        }
    }

    // Header bar
    Item {
        anchors.top: parent.top
        anchors.topMargin: 16
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 22
        anchors.rightMargin: 22
        height: 18

        Text {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("1UP  READY")
            color: Style.neonCyan
            font.family: Style.fontPixel
            font.pixelSize: 10
            font.bold: true
        }

        Text {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("CRT-88 // FELGO")
            color: Style.textMuted
            font.family: Style.fontPixel
            font.pixelSize: 10
        }
    }

    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 8
        width: 308
        spacing: 20

        // Logo emblem and title
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 14

            // Animated T-piece emblem
            Item {
                width: 96
                height: 64
                anchors.horizontalCenter: parent.horizontalCenter

                Item {
                    width: 96
                    height: 64

                    SequentialAnimation on y {
                        loops: Animation.Infinite
                        running: root.visible

                        NumberAnimation {
                            to: -4
                            duration: 900
                            easing.type: Easing.InOutSine
                        }
                        NumberAnimation {
                            to: 0
                            duration: 900
                            easing.type: Easing.InOutSine
                        }
                    }

                    Repeater {
                        model: [
                            { x: 32, y: 0, type: 5 },  // Z (magenta)
                            { x: 0, y: 32, type: 1 },  // I (cyan)
                            { x: 32, y: 32, type: 2 }, // O (yellow)
                            { x: 64, y: 32, type: 4 }  // S (green)
                        ]

                        delegate: Item {
                            id: emblemCell

                            required property var modelData

                            x: modelData.x
                            y: modelData.y
                            width: 30
                            height: 30

                            Rectangle {
                                x: 3
                                y: 3
                                width: 28
                                height: 28
                                color: Style.deepShadow
                            }

                            BlockCell {
                                width: 28
                                height: 28
                                pieceType: emblemCell.modelData.type
                            }
                        }
                    }
                }
            }

            // Layered title text (Press Start 2P)
            Item {
                width: parent.width
                height: 40

                Repeater {
                    model: [
                        { offset: 3, color: Style.neonMagenta },
                        { offset: 1, color: Style.neonCyan },
                        { offset: 0, color: Style.textPrimary }
                    ]

                    delegate: Text {
                        required property var modelData

                        anchors.centerIn: parent
                        anchors.horizontalCenterOffset: modelData.offset
                        anchors.verticalCenterOffset: modelData.offset
                        text: qsTr("KUBEDROP")
                        color: modelData.color
                        font.family: Style.fontDisplay
                        font.pixelSize: 27
                    }
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("NEON BLOCK PUZZLE + GRAVITY PULSE")
                color: Style.neonCyan
                font.family: Style.fontPixel
                font.pixelSize: 10
            }
        }

        // Mode selector
        Rectangle {
            width: parent.width
            height: 112
            color: Style.panelBg
            border.width: 2
            border.color: Style.panelBorder

            Column {
                anchors.fill: parent
                anchors.margins: 11
                spacing: 9

                Text {
                    text: qsTr("SELECT MODE")
                    color: Style.textMuted
                    font.family: Style.fontPixel
                    font.pixelSize: 10
                    font.bold: true
                }

                Row {
                    width: parent.width
                    spacing: 8

                    ActionButton {
                        width: (parent.width - 8) / 2
                        height: 38
                        fontSize: 11
                        text: qsTr("ENDLESS")
                        accentColor: root.isEndless ? Style.neonCyan : Style.panelBorder
                        fillColor: root.isEndless ? Style.fillCyan : Style.panelInset
                        textColor: root.isEndless ? Style.neonCyan : Style.textSecondary
                        onClicked: root.selectedMode = Engine.Endless
                    }

                    ActionButton {
                        width: (parent.width - 8) / 2
                        height: 38
                        fontSize: 11
                        text: qsTr("SPRINT 40L")
                        accentColor: !root.isEndless ? Style.neonLime : Style.panelBorder
                        fillColor: !root.isEndless ? Style.fillLime : Style.panelInset
                        textColor: !root.isEndless ? Style.neonLime : Style.textSecondary
                        onClicked: root.selectedMode = Engine.Sprint40
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.isEndless
                        ? qsTr("SURVIVE RISING SPEED & FIRE PULSE")
                        : qsTr("CLEAR 40 LINES AGAINST THE CLOCK")
                    color: Style.textSecondary
                    font.family: Style.fontPixel
                    font.pixelSize: 9
                }
            }
        }

        // Saved high scores
        Rectangle {
            width: parent.width
            height: 84
            color: Style.wellBg
            border.width: 2
            border.color: Style.panelBorder

            Row {
                anchors.fill: parent
                anchors.margins: 10

                StatReadout {
                    width: parent.width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    label: qsTr("HI-SCORE")
                    labelSize: 10
                    value: root.bestEndlessScore > 0 ? String(root.bestEndlessScore) : "000000"
                    valueSize: 13
                    valueColor: Style.neonYellow
                    caption: (root.bestEndlessScore > 0 || root.bestEndlessLines > 0)
                        ? qsTr("%1 LINES").arg(root.bestEndlessLines)
                        : qsTr("NO RUN YET")
                }

                Rectangle {
                    width: 2
                    height: parent.height - 8
                    anchors.verticalCenter: parent.verticalCenter
                    color: Style.panelBorder
                }

                StatReadout {
                    width: parent.width / 2 - 2
                    anchors.verticalCenter: parent.verticalCenter
                    label: qsTr("40L RECORD")
                    labelSize: 10
                    value: root.bestSprintMs > 0 ? Style.formatTime(root.bestSprintMs) : "--:--.-"
                    valueSize: 13
                    valueColor: Style.neonLime
                    caption: root.bestSprintMs > 0 ? qsTr("40L CLEARED") : qsTr("NO RUN YET")
                }
            }
        }

        // Start and audio toggle buttons
        Column {
            width: parent.width
            spacing: 10

            ActionButton {
                width: parent.width
                height: 48
                useDisplayFont: true
                fontSize: 13
                accentColor: Style.neonMagenta
                fillColor: Style.fillMagenta
                textColor: Style.textPrimary
                text: qsTr("PRESS START")
                onClicked: root.startRequested(root.selectedMode)
            }

            ActionButton {
                width: parent.width
                height: 36
                fontSize: 11
                accentColor: Style.panelBorder
                textColor: Style.textSecondary
                text: root.soundEnabled ? qsTr("SFX: ON") : qsTr("SFX: MUTED")
                onClicked: root.soundToggled()
            }
        }

        // Footer tip
        Text {
            objectName: "footerTip"
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.desktopHints
                ? qsTr("4 LINES = FULL PULSE · PRESS [E] TO DROP ALL KUBES")
                : qsTr("4 LINES = FULL PULSE · FLICK UP TO DROP ALL KUBES")
            color: Style.neonYellow
            font.family: Style.fontPixel
            font.pixelSize: 9
            wrapMode: Text.WordWrap

            SequentialAnimation on opacity {
                loops: Animation.Infinite
                running: root.visible

                NumberAnimation { to: 0.45; duration: 800 }
                NumberAnimation { to: 1.0; duration: 800 }
            }
        }
    }

    // Desktop keyboard navigation for title screen
    Item {
        id: menuKeyboard

        Keys.onPressed: event => {
            if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier)) {
                return
            }
            if (event.isAutoRepeat) {
                return
            }

            switch (event.key) {
            case Qt.Key_Left:
            case Qt.Key_A:
                root.selectedMode = Engine.Endless
                break
            case Qt.Key_Right:
            case Qt.Key_D:
                root.selectedMode = Engine.Sprint40
                break
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                root.startRequested(root.selectedMode)
                break
            case Qt.Key_M:
                root.soundToggled()
                break
            default:
                return
            }
            event.accepted = true
        }
    }
}
