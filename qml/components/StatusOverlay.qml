import QtQuick
import KubeDrop
import KubeDropUI

Item {
    id: root

    required property Engine engine
    property bool newRecord: false

    signal resumeRequested
    signal restartRequested
    signal menuRequested

    readonly property bool isPaused: engine.state === Engine.Paused
    readonly property bool isOver: engine.state === Engine.Over
    readonly property bool isVictory: engine.state === Engine.Victory
    readonly property bool active: isPaused || isOver || isVictory

    visible: opacity > 0
    opacity: active ? 1.0 : 0.0

    Behavior on opacity {
        NumberAnimation {
            duration: 180
            easing.type: Easing.OutQuad
        }
    }

    // Dimmed modal backdrop
    Rectangle {
        anchors.fill: parent
        color: "#CC070D19"
    }

    // Absorb pointer events while overlay is open
    MouseArea {
        anchors.fill: parent
    }

    Rectangle {
        width: 268
        height: contentColumn.implicitHeight + 44
        anchors.centerIn: parent
        radius: Theme.radiusLarge
        color: Theme.surface
        border.width: 1
        border.color: root.isVictory ? Theme.success : Theme.boardBorder

        Column {
            id: contentColumn

            anchors.centerIn: parent
            width: parent.width - 40
            spacing: 12

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: {
                    if (root.isVictory) {
                        return qsTr("SPRINT COMPLETE")
                    }
                    if (root.isOver) {
                        return qsTr("ROUND OVER")
                    }
                    return qsTr("PAUSED")
                }
                color: {
                    if (root.isVictory) {
                        return Theme.success
                    }
                    if (root.isOver) {
                        return Theme.danger
                    }
                    return Theme.textPrimary
                }
                font.pixelSize: 21
                font.bold: true
                font.letterSpacing: 1.2
            }

            Rectangle {
                visible: root.newRecord && (root.isOver || root.isVictory)
                anchors.horizontalCenter: parent.horizontalCenter
                width: badgeText.implicitWidth + 20
                height: 24
                radius: 12
                color: Qt.rgba(Theme.accentWarm.r, Theme.accentWarm.g, Theme.accentWarm.b, 0.18)
                border.width: 1
                border.color: Theme.accentWarm

                Text {
                    id: badgeText

                    anchors.centerIn: parent
                    text: qsTr("NEW PERSONAL BEST")
                    color: Theme.accentWarm
                    font.pixelSize: 10
                    font.bold: true
                    font.letterSpacing: 0.9
                }
            }

            // Summary metrics box
            Rectangle {
                visible: root.isOver || root.isVictory
                width: parent.width
                height: 66
                radius: Theme.radiusMedium
                color: Theme.boardBg
                border.width: 1
                border.color: Theme.surfaceBorder

                Row {
                    anchors.centerIn: parent
                    spacing: 22

                    Column {
                        spacing: 2

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.engine.mode === Engine.Sprint40 ? qsTr("TIME") : qsTr("SCORE")
                            color: Theme.textMuted
                            font.pixelSize: 10
                            font.bold: true
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.engine.mode === Engine.Sprint40
                                ? Theme.formatTime(root.engine.elapsedMs)
                                : root.engine.score
                            color: Theme.textPrimary
                            font.pixelSize: 17
                            font.bold: true
                        }
                    }

                    Column {
                        spacing: 2

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTr("LINES")
                            color: Theme.textMuted
                            font.pixelSize: 10
                            font.bold: true
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.engine.lines
                            color: Theme.textPrimary
                            font.pixelSize: 17
                            font.bold: true
                        }
                    }

                    Column {
                        spacing: 2

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTr("LEVEL")
                            color: Theme.textMuted
                            font.pixelSize: 10
                            font.bold: true
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.engine.level
                            color: Theme.textPrimary
                            font.pixelSize: 17
                            font.bold: true
                        }
                    }
                }
            }

            ActionButton {
                width: parent.width
                primary: true
                text: root.isPaused ? qsTr("RESUME") : qsTr("PLAY AGAIN")
                onClicked: {
                    if (root.isPaused) {
                        root.resumeRequested()
                    } else {
                        root.restartRequested()
                    }
                }
            }

            ActionButton {
                visible: root.isPaused
                width: parent.width
                text: qsTr("RESTART")
                onClicked: root.restartRequested()
            }

            ActionButton {
                width: parent.width
                text: qsTr("MAIN MENU")
                onClicked: root.menuRequested()
            }
        }
    }
}
