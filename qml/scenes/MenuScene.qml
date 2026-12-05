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

    // Full-screen background filling any device aspect ratio
    Rectangle {
        anchors.fill: root.gameWindowAnchorItem
        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.bgTop }
            GradientStop { position: 1.0; color: Theme.bgBottom }
        }
    }

    Column {
        anchors.centerIn: parent
        width: 300
        spacing: 22

        // Brand emblem & title
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12

            // Stylized 4-block T-emblem
            Item {
                width: 84
                height: 56
                anchors.horizontalCenter: parent.horizontalCenter

                Repeater {
                    model: [
                        { x: 28, y: 0, color: "#C084FC" },
                        { x: 0, y: 28, color: "#22D3EE" },
                        { x: 28, y: 28, color: "#38BDF8" },
                        { x: 56, y: 28, color: "#FACC15" }
                    ]

                    delegate: Rectangle {
                        required property var modelData

                        x: modelData.x + 2
                        y: modelData.y + 2
                        width: 24
                        height: 24
                        radius: 4
                        color: modelData.color

                        Rectangle {
                            anchors.top: parent.top
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.margins: 2
                            height: 5
                            radius: 2
                            color: "#FFFFFF"
                            opacity: 0.34
                        }
                    }
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("KUBEDROP")
                color: Theme.textPrimary
                font.pixelSize: 34
                font.bold: true
                font.letterSpacing: 3.0
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Fast, crisp falling-block puzzle")
                color: Theme.textMuted
                font.pixelSize: 13
            }
        }

        // Mode picker card
        Rectangle {
            width: parent.width
            height: 112
            radius: Theme.radiusLarge
            color: Theme.surface
            border.width: 1
            border.color: Theme.surfaceBorder

            Column {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                Text {
                    text: qsTr("SELECT MODE")
                    color: Theme.textMuted
                    font.pixelSize: 10
                    font.bold: true
                    font.letterSpacing: 1.2
                }

                Row {
                    width: parent.width
                    spacing: 8

                    ActionButton {
                        width: (parent.width - 8) / 2
                        height: 38
                        text: qsTr("ENDLESS")
                        primary: root.selectedMode === Engine.Endless
                        onClicked: root.selectedMode = Engine.Endless
                    }

                    ActionButton {
                        width: (parent.width - 8) / 2
                        height: 38
                        text: qsTr("SPRINT 40L")
                        primary: root.selectedMode === Engine.Sprint40
                        onClicked: root.selectedMode = Engine.Sprint40
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.selectedMode === Engine.Endless
                        ? qsTr("Survive rising gravity and chase high scores.")
                        : qsTr("Clear 40 lines against the stopwatch.")
                    color: Theme.textSecondary
                    font.pixelSize: 11
                }
            }
        }

        // Personal bests card (persisted via Felgo Storage)
        Rectangle {
            width: parent.width
            height: 82
            radius: Theme.radiusLarge
            color: Theme.surface
            border.width: 1
            border.color: Theme.surfaceBorder

            Row {
                anchors.fill: parent
                anchors.margins: 12

                Column {
                    width: parent.width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("BEST ENDLESS")
                        color: Theme.textMuted
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 0.8
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.bestEndlessScore > 0 ? root.bestEndlessScore : "—"
                        color: Theme.accent
                        font.pixelSize: 20
                        font.bold: true
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.bestEndlessLines > 0
                            ? qsTr("%1 lines").arg(root.bestEndlessLines)
                            : qsTr("No runs yet")
                        color: Theme.textMuted
                        font.pixelSize: 10
                    }
                }

                Rectangle {
                    width: 1
                    height: parent.height - 8
                    anchors.verticalCenter: parent.verticalCenter
                    color: Theme.surfaceBorder
                }

                Column {
                    width: parent.width / 2 - 1
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("BEST SPRINT 40L")
                        color: Theme.textMuted
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 0.8
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.bestSprintMs > 0 ? Theme.formatTime(root.bestSprintMs) : "—"
                        color: Theme.success
                        font.pixelSize: 20
                        font.bold: true
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.bestSprintMs > 0 ? qsTr("40 lines cleared") : qsTr("No runs yet")
                        color: Theme.textMuted
                        font.pixelSize: 10
                    }
                }
            }
        }

        // Primary CTA & audio toggle
        Column {
            width: parent.width
            spacing: 10

            ActionButton {
                width: parent.width
                height: 48
                primary: true
                fontSize: 16
                text: qsTr("PLAY")
                onClicked: root.startRequested(root.selectedMode)
            }

            ActionButton {
                width: parent.width
                height: 40
                fontSize: 13
                text: root.soundEnabled ? qsTr("SOUND: ON") : qsTr("SOUND: OFF")
                onClicked: root.soundToggled()
            }
        }
    }
}
