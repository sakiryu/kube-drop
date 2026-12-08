import QtQuick
import KubeDrop
import KubeDropUI

Item {
    id: root

    required property Engine engine
    property bool newRecord: false
    property int endLockoutMs: 400
    property bool endButtonsLocked: false

    signal resumeRequested
    signal restartRequested
    signal menuRequested

    readonly property bool isPaused: engine.state === Engine.Paused
    readonly property bool isOver: engine.state === Engine.Over
    readonly property bool isVictory: engine.state === Engine.Victory
    readonly property bool isEndState: isOver || isVictory
    readonly property bool isSprint: engine.mode === Engine.Sprint40
    readonly property bool active: isPaused || isEndState
    readonly property color accentColor: isVictory ? Style.neonLime
                                       : isOver    ? Style.neonMagenta
                                       :             Style.neonCyan

    enabled: active
    visible: opacity > 0
    opacity: active ? 1.0 : 0.0

    onIsEndStateChanged: {
        if (isEndState && endLockoutMs > 0) {
            endButtonsLocked = true
            endLockoutTimer.restart()
        } else {
            endLockoutTimer.stop()
            endButtonsLocked = false
        }
    }

    Timer {
        id: endLockoutTimer

        interval: Math.max(0, root.endLockoutMs)
        repeat: false
        onTriggered: root.endButtonsLocked = false
    }

    Behavior on opacity {
        NumberAnimation {
            duration: 180
            easing.type: Easing.OutQuad
        }
    }

    // Dimmed background scrim
    Rectangle {
        anchors.fill: parent
        color: Style.scrimBg
    }

    // Block pointer input behind modal
    MouseArea {
        anchors.fill: parent
    }

    Item {
        width: 282
        height: contentColumn.implicitHeight + 48
        anchors.centerIn: parent

        // Drop shadow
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

                        objectName: "modalHeading"
                        anchors.centerIn: parent
                        text: root.isVictory ? qsTr("STAGE CLEAR!")
                            : root.isOver    ? qsTr("ROUND OVER")
                            :                  qsTr("PAUSED")
                        color: root.accentColor
                        font.family: Style.fontDisplay
                        font.pixelSize: 14
                    }
                }

                Rectangle {
                    objectName: "newRecordBadge"
                    visible: root.newRecord && root.isEndState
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

                // Round summary stats
                Rectangle {
                    visible: root.isEndState
                    width: parent.width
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
                            label: root.isSprint ? qsTr("TIME") : qsTr("SCORE")
                            value: root.isSprint
                                ? Style.formatTime(root.engine.elapsedMs)
                                : String(root.engine.score)
                            valueColor: Style.neonYellow
                            valueSize: 11
                        }

                        StatReadout {
                            width: parent.width * 0.28
                            anchors.verticalCenter: parent.verticalCenter
                            label: qsTr("LINES")
                            value: String(root.engine.lines)
                            valueColor: Style.neonCyan
                            valueSize: 11
                        }

                        StatReadout {
                            width: parent.width * 0.26
                            anchors.verticalCenter: parent.verticalCenter
                            label: qsTr("LVL")
                            value: String(root.engine.level)
                            valueColor: Style.neonLime
                            valueSize: 11
                        }
                    }
                }

                ActionButton {
                    objectName: "primaryActionButton"
                    width: parent.width
                    useDisplayFont: true
                    fontSize: 11
                    accentColor: Style.neonCyan
                    fillColor: Style.fillCyan
                    textColor: Style.neonCyan
                    text: root.isPaused ? qsTr("RESUME") : qsTr("PLAY AGAIN")
                    onClicked: {
                        if (root.isPaused) {
                            root.resumeRequested()
                        } else if (!root.endButtonsLocked) {
                            root.restartRequested()
                        }
                    }
                }

                ActionButton {
                    objectName: "restartButton"
                    visible: root.isPaused
                    width: parent.width
                    accentColor: Style.neonYellow
                    textColor: Style.neonYellow
                    text: qsTr("RESTART")
                    onClicked: root.restartRequested()
                }

                ActionButton {
                    objectName: "menuActionButton"
                    width: parent.width
                    accentColor: Style.panelBorder
                    textColor: Style.textSecondary
                    text: qsTr("MAIN MENU")
                    onClicked: {
                        if (root.isPaused || !root.endButtonsLocked) {
                            root.menuRequested()
                        }
                    }
                }
            }
        }
    }
}
