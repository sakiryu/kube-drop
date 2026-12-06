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

    signal startRequested(int mode)
    signal soundToggled

    width: 360
    height: 640
    opacity: 0
    visible: opacity > 0

    Behavior on opacity {
        NumberAnimation {
            duration: 220
            easing.type: Easing.OutQuad
        }
    }

    // Full-screen retro CRT grid & scanline backdrop
    ArcadeBackdrop {
        anchors.fill: root.gameWindowAnchorItem
    }

    // Classic arcade header bar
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
            color: Theme.neonCyan
            font.family: Theme.fontPixel
            font.pixelSize: 10
            font.bold: true
        }

        Text {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("CRT-88 // FELGO")
            color: Theme.textMuted
            font.family: Theme.fontPixel
            font.pixelSize: 10
        }
    }

    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 8
        width: 308
        spacing: 20

        // Retro arcade marquee emblem + 3D neon pixel logo
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 14

            // Gently bobbing 8-bit T-piece pixel emblem
            Item {
                width: 96
                height: 64
                anchors.horizontalCenter: parent.horizontalCenter

                Item {
                    id: emblemFloat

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
                            { x: 32, y: 0, color: "#FF2A85" },
                            { x: 0, y: 32, color: "#00F0FF" },
                            { x: 32, y: 32, color: "#FFE600" },
                            { x: 64, y: 32, color: "#39FF88" }
                        ]

                        delegate: Item {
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
                                color: Theme.deepShadow
                            }

                            Rectangle {
                                width: 28
                                height: 28
                                color: parent.modelData.color
                                border.width: 2
                                border.color: Theme.deepShadow

                                Rectangle {
                                    anchors.top: parent.top
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.margins: 2
                                    height: 3
                                    color: "#FFFFFF"
                                    opacity: 0.60
                                }

                                Rectangle {
                                    anchors.top: parent.top
                                    anchors.bottom: parent.bottom
                                    anchors.left: parent.left
                                    anchors.margins: 2
                                    width: 3
                                    color: "#FFFFFF"
                                    opacity: 0.35
                                }

                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.margins: 2
                                    height: 3
                                    color: "#000000"
                                    opacity: 0.40
                                }

                                Rectangle {
                                    x: 4
                                    y: 4
                                    width: 3
                                    height: 3
                                    color: "#FFFFFF"
                                    opacity: 0.95
                                }
                            }
                        }
                    }
                }
            }

            // Layered 3D Neon Pixel Marquee Title (Press Start 2P)
            Item {
                width: parent.width
                height: 40

                // Deep magenta retro shadow
                Text {
                    anchors.centerIn: parent
                    anchors.horizontalCenterOffset: 3
                    anchors.verticalCenterOffset: 3
                    text: qsTr("KUBEDROP")
                    color: Theme.neonMagenta
                    font.family: Theme.fontDisplay
                    font.pixelSize: 27
                }

                // Mid cyan neon edge
                Text {
                    anchors.centerIn: parent
                    anchors.horizontalCenterOffset: 1
                    anchors.verticalCenterOffset: 1
                    text: qsTr("KUBEDROP")
                    color: Theme.neonCyan
                    font.family: Theme.fontDisplay
                    font.pixelSize: 27
                }

                // Crisp phosphor white foreground
                Text {
                    anchors.centerIn: parent
                    text: qsTr("KUBEDROP")
                    color: Theme.textPrimary
                    font.family: Theme.fontDisplay
                    font.pixelSize: 27
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("NEON BLOCK PUZZLE + GRAVITY PULSE")
                color: Theme.neonCyan
                font.family: Theme.fontPixel
                font.pixelSize: 10
            }
        }

        // Mode select cartridge panel
        Rectangle {
            width: parent.width
            height: 112
            color: Theme.panelBg
            border.width: 2
            border.color: Theme.panelBorder

            Column {
                anchors.fill: parent
                anchors.margins: 11
                spacing: 9

                Text {
                    text: qsTr("SELECT MODE")
                    color: Theme.textMuted
                    font.family: Theme.fontPixel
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
                        accentColor: root.selectedMode === Engine.Endless ? Theme.neonCyan : Theme.panelBorder
                        fillColor: root.selectedMode === Engine.Endless ? "#122B45" : Theme.panelInset
                        textColor: root.selectedMode === Engine.Endless ? Theme.neonCyan : Theme.textSecondary
                        onClicked: root.selectedMode = Engine.Endless
                    }

                    ActionButton {
                        width: (parent.width - 8) / 2
                        height: 38
                        fontSize: 11
                        text: qsTr("SPRINT 40L")
                        accentColor: root.selectedMode === Engine.Sprint40 ? Theme.neonLime : Theme.panelBorder
                        fillColor: root.selectedMode === Engine.Sprint40 ? "#0E3024" : Theme.panelInset
                        textColor: root.selectedMode === Engine.Sprint40 ? Theme.neonLime : Theme.textSecondary
                        onClicked: root.selectedMode = Engine.Sprint40
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.selectedMode === Engine.Endless
                        ? qsTr("SURVIVE RISING SPEED & FIRE PULSE")
                        : qsTr("CLEAR 40 LINES AGAINST THE CLOCK")
                    color: Theme.textSecondary
                    font.family: Theme.fontPixel
                    font.pixelSize: 9
                }
            }
        }

        // Arcade attract-mode HI-SCORE table
        Rectangle {
            width: parent.width
            height: 84
            color: Theme.wellBg
            border.width: 2
            border.color: Theme.panelBorder

            Row {
                anchors.fill: parent
                anchors.margins: 10

                Column {
                    width: parent.width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 5

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("HI-SCORE")
                        color: Theme.textMuted
                        font.family: Theme.fontPixel
                        font.pixelSize: 10
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.bestEndlessScore > 0 ? root.bestEndlessScore : "000000"
                        color: Theme.neonYellow
                        font.family: Theme.fontDisplay
                        font.pixelSize: 13
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.bestEndlessLines > 0
                            ? qsTr("%1 LINES").arg(root.bestEndlessLines)
                            : qsTr("NO RUN YET")
                        color: Theme.textMuted
                        font.family: Theme.fontPixel
                        font.pixelSize: 9
                    }
                }

                Rectangle {
                    width: 2
                    height: parent.height - 8
                    anchors.verticalCenter: parent.verticalCenter
                    color: Theme.panelBorder
                }

                Column {
                    width: parent.width / 2 - 2
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 5

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("40L RECORD")
                        color: Theme.textMuted
                        font.family: Theme.fontPixel
                        font.pixelSize: 10
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.bestSprintMs > 0 ? Theme.formatTime(root.bestSprintMs) : "--:--.-"
                        color: Theme.neonLime
                        font.family: Theme.fontDisplay
                        font.pixelSize: 13
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.bestSprintMs > 0 ? qsTr("40L CLEARED") : qsTr("NO RUN YET")
                        color: Theme.textMuted
                        font.family: Theme.fontPixel
                        font.pixelSize: 9
                    }
                }
            }
        }

        // Primary arcade PRESS START & SFX buttons
        Column {
            width: parent.width
            spacing: 10

            ActionButton {
                width: parent.width
                height: 48
                useDisplayFont: true
                fontSize: 13
                accentColor: Theme.neonMagenta
                fillColor: "#3D0A33"
                textColor: Theme.textPrimary
                text: qsTr("PRESS START")
                onClicked: root.startRequested(root.selectedMode)
            }

            ActionButton {
                width: parent.width
                height: 36
                fontSize: 11
                accentColor: Theme.panelBorder
                textColor: Theme.textSecondary
                text: root.soundEnabled ? qsTr("SFX: ON") : qsTr("SFX: MUTED")
                onClicked: root.soundToggled()
            }
        }

        // Nostalgic blinking insert-tip footer
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("4 LINES = FULL PULSE · PRESS [E] TO DROP ALL KUBES")
            color: Theme.neonYellow
            font.family: Theme.fontPixel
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
}
