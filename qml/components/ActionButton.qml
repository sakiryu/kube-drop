import QtQuick
import KubeDropUI

Item {
    id: root

    property string text: ""
    property color fillColor: Theme.chassisLight
    property color textColor: Theme.ink
    property bool compact: false
    property bool active: true
    property int fontSize: compact ? 11 : 14

    signal clicked

    readonly property int shadowOffset: compact ? 2 : 3
    readonly property bool depressed: mouseArea.pressed && root.active

    implicitWidth: compact ? 42 : 160
    implicitHeight: compact ? 32 : 44

    // Hard mechanical drop shadow
    Rectangle {
        x: root.shadowOffset
        y: root.shadowOffset
        width: parent.width - root.shadowOffset
        height: parent.height - root.shadowOffset
        radius: root.compact ? 6 : Theme.radiusMedium
        color: Theme.ink
        opacity: root.active ? 1.0 : 0.35
    }

    // Physical keycap surface that depresses into its shadow
    Rectangle {
        id: cap

        x: root.depressed ? root.shadowOffset : 0
        y: root.depressed ? root.shadowOffset : 0
        width: parent.width - root.shadowOffset
        height: parent.height - root.shadowOffset
        radius: root.compact ? 6 : Theme.radiusMedium
        color: root.active ? root.fillColor : Theme.chassisInset
        border.width: 2
        border.color: Theme.ink

        Behavior on x {
            NumberAnimation {
                duration: 45
                easing.type: Easing.OutQuad
            }
        }

        Behavior on y {
            NumberAnimation {
                duration: 45
                easing.type: Easing.OutQuad
            }
        }

        // Subtle plastic catchlight along top edge
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 2
            anchors.leftMargin: 5
            anchors.rightMargin: 5
            height: 2
            radius: 1
            color: "#FFFFFF"
            opacity: root.active ? 0.32 : 0.0
        }

        Text {
            anchors.centerIn: parent
            text: root.text
            color: root.active ? root.textColor : Theme.inkLight
            font.pixelSize: root.fontSize
            font.bold: true
            font.letterSpacing: root.compact ? 0.4 : 1.0
        }
    }

    MouseArea {
        id: mouseArea

        anchors.fill: parent
        enabled: root.active
        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
}
