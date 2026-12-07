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
        ? Style.neonLime
        : (isOver ? Style.neonMagenta : Style.neonCyan)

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
            color: Style.panelBg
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
                        color: Style.deepShadow
                    }

                    Text {
                        id: modalHeading

                        anchors.centerIn: parent
                        text: root.isVictory
                            ? qsTr("STAGE CLEAR!")
                            : (root.isOver ? qsTr("ROUND OVER") : qsTr("PAUSED"))
                        color: root.accentColor
                        font.family: Style.fontDisplay
                        font.pixelSize: 14
                    }
                }

                Rectangle {
                    visible: root.newRecord && (root.isOver || root.isVictory)
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: badgeText.implicitWidth + 18
                    height: 24
                    color: Style.panelInset
                    border.width: 2
                    border.color: Style.neonYellow

                    Text {
                        id: badgeText

                        anchors.centerIn: parent
                        text: root.isSprint ? qsTr("* NEW BEST TIME *") : qsTr("* NEW HI-SCORE *")
                        color: Style.neonYellow
                        font.family: Style.fontPixel
                        font.pixelSize: 10
                        font.bold: true
                    }
                }

                // Arcade summary scoreboard
                Rectangle {
                    visible: root.isOver || root.isVictory
                    width: parent.width
                    height: 66
                    color: Style.wellBg
                    border.width: 2
                    border.color: Style.panelBorder

                    Row {
                        anchors.centerIn: parent
                        spacing: 18

                        StatReadout {
                            label: root.isSprint ? qsTr("TIME") : qsTr("SCORE")
                            value: root.isSprint
                                ? Style.formatTime(root.engine.elapsedMs)
                                : String(root.engine.score)
                            valueColor: Style.neonYellow
                            valueSize: 11
                        }

                        StatReadout {
                            label: qsTr("LINES")
                            value: String(root.engine.lines)
                            valueColor: Style.neonCyan
                            valueSize: 11
                        }

                        StatReadout {
                            label: qsTr("LVL")
                            value: String(root.engine.level)
                            valueColor: Style.neonLime
                            valueSize: 11
                        }
                    }
                }

                ActionButton {
                    width: parent.width
                    useDisplayFont: true
                    fontSize: 11
                    accentColor: Style.neonCyan
                    fillColor: "#14274A"
                    textColor: Style.neonCyan
                    text: root.isPaused ? qsTr("RESUME") : qsTr("PLAY AGAIN")
                    onClicked: root.isPaused ? root.resumeRequested() : root.restartRequested()
                }

                ActionButton {
                    visible: root.isPaused
                    width: parent.width
                    accentColor: Style.neonYellow
                    textColor: Style.neonYellow
                    text: qsTr("RESTART")
                    onClicked: root.restartRequested()
                }

                ActionButton {
                    width: parent.width
                    accentColor: Style.panelBorder
                    textColor: Style.textSecondary
                    text: qsTr("MAIN MENU")
                    onClicked: root.menuRequested()
                }
            }
        }
    }
}
