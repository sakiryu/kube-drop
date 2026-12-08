import QtQuick
import KubeDropUI

Item {
    id: root

    property string text: ""
    property color accentColor: Style.neonCyan
    property color fillColor: Style.panelBg
    property color textColor: Style.textPrimary
    property bool compact: false
    property bool active: true
    property bool useDisplayFont: false
    property int fontSize: compact ? 10 : 12

    signal clicked

    readonly property int shadowOffset: compact ? 2 : 3
    property real pressShift: (mouseArea.pressed && root.active) ? shadowOffset : 0

    Behavior on pressShift {
        NumberAnimation {
            duration: 40
            easing.type: Easing.OutQuad
        }
    }

    implicitWidth: compact ? 44 : 160
    implicitHeight: compact ? 32 : 44

    // Offset drop shadow
    Rectangle {
        x: root.shadowOffset
        y: root.shadowOffset
        width: parent.width - root.shadowOffset
        height: parent.height - root.shadowOffset
        color: root.active ? Qt.alpha(root.accentColor, 0.45) : Style.deepShadow
    }

    // Button surface
    Rectangle {
        x: root.pressShift
        y: root.pressShift
        width: parent.width - root.shadowOffset
        height: parent.height - root.shadowOffset
        color: root.active ? root.fillColor : Style.panelInset
        border.width: 2
        border.color: root.active ? root.accentColor : Style.panelBorder

        // Top highlight strip
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 2
            height: 2
            color: "#FFFFFF"
            opacity: root.active ? 0.24 : 0.0
        }

        // Bottom shade strip
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 2
            height: 2
            color: "#000000"
            opacity: 0.35
        }

        Text {
            anchors.centerIn: parent
            width: Math.max(0, parent.width - 8)
            horizontalAlignment: Text.AlignHCenter
            text: root.text
            color: root.active ? root.textColor : Style.textMuted
            font.family: root.useDisplayFont ? Style.fontDisplay : Style.fontPixel
            font.pixelSize: root.fontSize
            font.bold: !root.useDisplayFont
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 6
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
