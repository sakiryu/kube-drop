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
    readonly property bool isSprint: engine.mode === Engine.Sprint40
    readonly property bool active: isPaused || isOver || isVictory
    readonly property color accentColor: isVictory
        ? Theme.neonLime
        : (isOver ? Theme.neonMagenta : Theme.neonCyan)

    enabled: active
    visible: opacity > 0
    opacity: active ? 1.0 : 0.0

    Behavior on opacity {
        NumberAnimation {
            duration: 180
            easing.type: Easing.OutQuad
        }
    }

    // Deep CRT backdrop scrim
    Rectangle {
        anchors.fill: parent
        color: "#D9060212"
    }

    // Absorb pointer events while overlay is open
    MouseArea {
        anchors.fill: parent
    }

    Item {
        width: 282
        height: contentColumn.implicitHeight + 48
        anchors.centerIn: parent

        // Neon pixel drop shadow
        Rectangle {
            x: 4
            y: 4
            width: parent.width - 4
            height: parent.height - 4
            color: Qt.alpha(root.accentColor, 0.45)
        }

        Rectangle {
            width: parent.width - 4
            height: parent.height - 4
            color: Theme.panelBg
            border.width: 2
            border.color: root.accentColor

            Column {
                id: contentColumn

                anchors.centerIn: parent
                width: parent.width - 32
                spacing: 14

                Item {
                    width: parent.width
                    height: 22

                    Text {
                        anchors.centerIn: parent
                        anchors.horizontalCenterOffset: 2
                        anchors.verticalCenterOffset: 2
                        text: modalHeading.text
                        font: modalHeading.font
                        color: Theme.deepShadow
                    }

                    Text {
                        id: modalHeading

                        anchors.centerIn: parent
                        text: root.isVictory
                            ? qsTr("STAGE CLEAR!")
                            : (root.isOver ? qsTr("ROUND OVER") : qsTr("PAUSED"))
                        color: root.accentColor
                        font.family: Theme.fontDisplay
                        font.pixelSize: 14
                    }
                }

                Rectangle {
                    visible: root.newRecord && (root.isOver || root.isVictory)
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: badgeText.implicitWidth + 18
                    height: 24
                    color: Theme.panelInset
                    border.width: 2
                    border.color: Theme.neonYellow

                    Text {
                        id: badgeText

                        anchors.centerIn: parent
                        text: root.isSprint ? qsTr("* NEW BEST TIME *") : qsTr("* NEW HI-SCORE *")
                        color: Theme.neonYellow
                        font.family: Theme.fontPixel
                        font.pixelSize: 10
                        font.bold: true
                    }
                }

                // Arcade summary scoreboard
                Rectangle {
                    visible: root.isOver || root.isVictory
                    width: parent.width
                    height: 66
                    color: Theme.wellBg
                    border.width: 2
                    border.color: Theme.panelBorder

                    Row {
                        anchors.centerIn: parent
                        spacing: 18

                        StatReadout {
                            label: root.isSprint ? qsTr("TIME") : qsTr("SCORE")
                            value: root.isSprint
                                ? Theme.formatTime(root.engine.elapsedMs)
                                : String(root.engine.score)
                            valueColor: Theme.neonYellow
                            valueSize: 11
                        }

                        StatReadout {
                            label: qsTr("LINES")
                            value: String(root.engine.lines)
                            valueColor: Theme.neonCyan
                            valueSize: 11
                        }

                        StatReadout {
                            label: qsTr("LVL")
                            value: String(root.engine.level)
                            valueColor: Theme.neonLime
                            valueSize: 11
                        }
                    }
                }

                ActionButton {
                    width: parent.width
                    useDisplayFont: true
                    fontSize: 11
                    accentColor: Theme.neonCyan
                    fillColor: "#14274A"
                    textColor: Theme.neonCyan
                    text: root.isPaused ? qsTr("RESUME") : qsTr("PLAY AGAIN")
                    onClicked: root.isPaused ? root.resumeRequested() : root.restartRequested()
                }

                ActionButton {
                    visible: root.isPaused
                    width: parent.width
                    accentColor: Theme.neonYellow
                    textColor: Theme.neonYellow
                    text: qsTr("RESTART")
                    onClicked: root.restartRequested()
                }

                ActionButton {
                    width: parent.width
                    accentColor: Theme.panelBorder
                    textColor: Theme.textSecondary
                    text: qsTr("MAIN MENU")
                    onClicked: root.menuRequested()
                }
            }
        }
    }
}
