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

    // Warm dark translucent scrim
    Rectangle {
        anchors.fill: parent
        color: "#BF1A1816"
    }

    // Absorb pointer events while modal is active
    MouseArea {
        anchors.fill: parent
    }

    Item {
        width: 276
        height: contentColumn.implicitHeight + 48
        anchors.centerIn: parent

        // Hard offset shadow
        Rectangle {
            x: 4
            y: 4
            width: parent.width - 4
            height: parent.height - 4
            radius: Theme.radiusLarge
            color: Theme.ink
        }

        // Warm matte hardware card
        Rectangle {
            width: parent.width - 4
            height: parent.height - 4
            radius: Theme.radiusLarge
            color: Theme.chassis
            border.width: 2.5
            border.color: Theme.ink

            Column {
                id: contentColumn

                anchors.centerIn: parent
                width: parent.width - 36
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
                            return Theme.sage
                        }
                        if (root.isOver) {
                            return Theme.vermilion
                        }
                        return Theme.ink
                    }
                    font.pixelSize: 20
                    font.bold: true
                    font.letterSpacing: 1.4
                }

                Rectangle {
                    visible: root.newRecord && (root.isOver || root.isVictory)
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: badgeText.implicitWidth + 22
                    height: 24
                    radius: 12
                    color: Theme.mustard
                    border.width: 1.5
                    border.color: Theme.ink

                    Text {
                        id: badgeText

                        anchors.centerIn: parent
                        text: qsTr("NEW PERSONAL BEST")
                        color: Theme.ink
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 0.9
                    }
                }

                // Recessed LCD summary readout
                Rectangle {
                    visible: root.isOver || root.isVictory
                    width: parent.width
                    height: 64
                    radius: Theme.radiusMedium
                    color: Theme.screen
                    border.width: 2
                    border.color: Theme.ink

                    Row {
                        anchors.centerIn: parent
                        spacing: 20

                        Column {
                            spacing: 2

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: root.engine.mode === Engine.Sprint40 ? qsTr("TIME") : qsTr("SCORE")
                                color: Theme.screenMuted
                                font.pixelSize: 9
                                font.bold: true
                                font.letterSpacing: 0.8
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: root.engine.mode === Engine.Sprint40
                                    ? Theme.formatTime(root.engine.elapsedMs)
                                    : root.engine.score
                                color: Theme.mustard
                                font.pixelSize: 16
                                font.bold: true
                            }
                        }

                        Column {
                            spacing: 2

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: qsTr("LINES")
                                color: Theme.screenMuted
                                font.pixelSize: 9
                                font.bold: true
                                font.letterSpacing: 0.8
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: root.engine.lines
                                color: Theme.screenText
                                font.pixelSize: 16
                                font.bold: true
                            }
                        }

                        Column {
                            spacing: 2

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: qsTr("LEVEL")
                                color: Theme.screenMuted
                                font.pixelSize: 9
                                font.bold: true
                                font.letterSpacing: 0.8
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: root.engine.level
                                color: Theme.sage
                                font.pixelSize: 16
                                font.bold: true
                            }
                        }
                    }
                }

                ActionButton {
                    width: parent.width
                    fillColor: Theme.vermilion
                    textColor: Theme.chassisLight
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
}
