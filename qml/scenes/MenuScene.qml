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

    // Matte warm cream hardware casing filling any aspect ratio
    Rectangle {
        anchors.fill: root.gameWindowAnchorItem
        color: Theme.chassis
    }

    // Hardware faceplate header strip: serial stamp + Braun-style speaker grille
    Item {
        id: hardwareHeader

        anchors.top: parent.top
        anchors.topMargin: 16
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        height: 22

        Row {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            spacing: 7

            Rectangle {
                width: 8
                height: 8
                radius: 4
                anchors.verticalCenter: parent.verticalCenter
                color: Theme.vermilion
                border.width: 1.5
                border.color: Theme.ink
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("KD-01 // POCKET")
                color: Theme.inkSoft
                font.pixelSize: 10
                font.bold: true
                font.letterSpacing: 1.4
            }
        }

        // Perforated pocket-console speaker grille
        Grid {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            columns: 6
            rows: 2
            spacing: 4

            Repeater {
                model: 12

                delegate: Rectangle {
                    width: 3.5
                    height: 3.5
                    radius: 1.75
                    color: Theme.ink
                    opacity: 0.72
                }
            }
        }
    }

    // Main faceplate stack
    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 10
        width: 304
        spacing: 18

        // Brand emblem & bold geometric title
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 10

            // Chunky Bauhaus T-block emblem with hard ink shadow
            Item {
                width: 92
                height: 62
                anchors.horizontalCenter: parent.horizontalCenter

                Repeater {
                    model: [
                        { x: 30, y: 0, color: "#FF4F24" },
                        { x: 0, y: 30, color: "#00A7C4" },
                        { x: 30, y: 30, color: "#F5B82E" },
                        { x: 60, y: 30, color: "#2A62FF" }
                    ]

                    delegate: Item {
                        required property var modelData

                        x: modelData.x
                        y: modelData.y
                        width: 28
                        height: 28

                        Rectangle {
                            x: 2.5
                            y: 2.5
                            width: 26
                            height: 26
                            radius: 5
                            color: Theme.ink
                        }

                        Rectangle {
                            width: 26
                            height: 26
                            radius: 5
                            color: parent.modelData.color
                            border.width: 2
                            border.color: Theme.ink

                            Rectangle {
                                anchors.top: parent.top
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.margins: 3
                                height: 3
                                radius: 1.5
                                color: "#FFFFFF"
                                opacity: 0.40
                            }
                        }
                    }
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("KUBEDROP")
                color: Theme.ink
                font.pixelSize: 34
                font.bold: true
                font.letterSpacing: 3.5
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("TACTILE PUZZLE · GRAVITY PULSE")
                color: Theme.inkSoft
                font.pixelSize: 10
                font.bold: true
                font.letterSpacing: 1.4
            }
        }

        // Recessed hardware mode-selector tray
        Rectangle {
            width: parent.width
            height: 112
            radius: Theme.radiusLarge
            color: Theme.chassisInset
            border.width: 2
            border.color: Theme.ink

            Column {
                anchors.fill: parent
                anchors.margins: 11
                spacing: 9

                Text {
                    text: qsTr("MODE SELECT")
                    color: Theme.inkSoft
                    font.pixelSize: 9
                    font.bold: true
                    font.letterSpacing: 1.4
                }

                Row {
                    width: parent.width
                    spacing: 8

                    ActionButton {
                        width: (parent.width - 8) / 2
                        height: 38
                        fontSize: 12
                        text: qsTr("ENDLESS")
                        fillColor: root.selectedMode === Engine.Endless ? Theme.cobalt : Theme.chassisLight
                        textColor: root.selectedMode === Engine.Endless ? Theme.chassisLight : Theme.ink
                        onClicked: root.selectedMode = Engine.Endless
                    }

                    ActionButton {
                        width: (parent.width - 8) / 2
                        height: 38
                        fontSize: 12
                        text: qsTr("SPRINT 40L")
                        fillColor: root.selectedMode === Engine.Sprint40 ? Theme.sage : Theme.chassisLight
                        textColor: root.selectedMode === Engine.Sprint40 ? Theme.chassisLight : Theme.ink
                        onClicked: root.selectedMode = Engine.Sprint40
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.selectedMode === Engine.Endless
                        ? qsTr("Stack smart, fire Gravity Pulse, chase high scores.")
                        : qsTr("Clear 40 lines as fast as possible against the clock.")
                    color: Theme.inkSoft
                    font.pixelSize: 11
                }
            }
        }

        // Recessed dark LCD Personal Bests instrument screen
        Item {
            width: parent.width
            height: 86

            Rectangle {
                x: 2.5
                y: 2.5
                width: parent.width - 2.5
                height: parent.height - 2.5
                radius: Theme.radiusLarge
                color: Theme.ink
            }

            Rectangle {
                width: parent.width - 2.5
                height: parent.height - 2.5
                radius: Theme.radiusLarge
                color: Theme.screen
                border.width: 2
                border.color: Theme.ink

                Row {
                    anchors.fill: parent
                    anchors.margins: 10

                    Column {
                        width: parent.width / 2
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 3

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTr("BEST ENDLESS")
                            color: Theme.screenMuted
                            font.pixelSize: 9
                            font.bold: true
                            font.letterSpacing: 1.0
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.bestEndlessScore > 0 ? root.bestEndlessScore : "—"
                            color: Theme.mustard
                            font.pixelSize: 20
                            font.bold: true
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.bestEndlessLines > 0
                                ? qsTr("%1 lines").arg(root.bestEndlessLines)
                                : qsTr("No runs yet")
                            color: Theme.screenMuted
                            font.pixelSize: 10
                        }
                    }

                    Rectangle {
                        width: 1
                        height: parent.height - 8
                        anchors.verticalCenter: parent.verticalCenter
                        color: Theme.screenDot
                    }

                    Column {
                        width: parent.width / 2 - 1
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 3

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTr("BEST SPRINT")
                            color: Theme.screenMuted
                            font.pixelSize: 9
                            font.bold: true
                            font.letterSpacing: 1.0
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.bestSprintMs > 0 ? Theme.formatTime(root.bestSprintMs) : "—"
                            color: Theme.sage
                            font.pixelSize: 20
                            font.bold: true
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.bestSprintMs > 0 ? qsTr("40 lines cleared") : qsTr("No runs yet")
                            color: Theme.screenMuted
                            font.pixelSize: 10
                        }
                    }
                }
            }
        }

        // Tactile mechanical PLAY & SFX keycaps
        Column {
            width: parent.width
            spacing: 10

            ActionButton {
                width: parent.width
                height: 48
                fontSize: 16
                fillColor: Theme.vermilion
                textColor: Theme.chassisLight
                text: qsTr("START ROUND")
                onClicked: root.startRequested(root.selectedMode)
            }

            ActionButton {
                width: parent.width
                height: 38
                fontSize: 12
                text: root.soundEnabled ? qsTr("AUDIO: ON") : qsTr("AUDIO: MUTED")
                onClicked: root.soundToggled()
            }
        }

        // Signature Gravity Pulse tip
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Clear 4 lines to charge PULSE · press E or swipe ↑ to collapse gaps")
            color: Theme.inkSoft
            font.pixelSize: 10
            wrapMode: Text.WordWrap
        }
    }
}
