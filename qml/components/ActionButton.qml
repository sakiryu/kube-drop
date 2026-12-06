import QtQuick
import KubeDropUI

Item {
    id: root

    property string text: ""
    property color accentColor: Theme.neonCyan
    property color fillColor: Theme.panelBg
    property color textColor: Theme.textPrimary
    property bool compact: false
    property bool active: true
    property bool useDisplayFont: false
    property int fontSize: compact ? 10 : 12

    signal clicked

    readonly property int shadowOffset: compact ? 2 : 3
    readonly property bool depressed: mouseArea.pressed && root.active

    implicitWidth: compact ? 44 : 160
    implicitHeight: compact ? 32 : 44

    // Crisp pixel neon drop-shadow
    Rectangle {
        x: root.shadowOffset
        y: root.shadowOffset
        width: parent.width - root.shadowOffset
        height: parent.height - root.shadowOffset
        color: root.active
            ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.45)
            : Theme.deepShadow
    }

    // Sharp pixel-beveled arcade button cap
    Rectangle {
        x: root.depressed ? root.shadowOffset : 0
        y: root.depressed ? root.shadowOffset : 0
        width: parent.width - root.shadowOffset
        height: parent.height - root.shadowOffset
        color: root.active ? root.fillColor : Theme.panelInset
        border.width: 2
        border.color: root.active ? root.accentColor : Theme.panelBorder

        Behavior on x {
            NumberAnimation {
                duration: 40
                easing.type: Easing.OutQuad
            }
        }

        Behavior on y {
            NumberAnimation {
                duration: 40
                easing.type: Easing.OutQuad
            }
        }

        // Top crisp pixel highlight strip
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 2
            anchors.leftMargin: 2
            anchors.rightMargin: 2
            height: 2
            color: "#FFFFFF"
            opacity: root.active ? 0.24 : 0.0
        }

        // Bottom crisp pixel bevel shade
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottomMargin: 2
            anchors.leftMargin: 2
            anchors.rightMargin: 2
            height: 2
            color: "#000000"
            opacity: 0.35
        }

        Text {
            anchors.centerIn: parent
            text: root.text
            color: root.active ? root.textColor : Theme.textMuted
            font.family: root.useDisplayFont ? Theme.fontDisplay : Theme.fontPixel
            font.pixelSize: root.fontSize
            font.bold: !root.useDisplayFont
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
