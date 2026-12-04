import Felgo
import QtQuick

GameWindow {
    id: root

    screenWidth: 420
    screenHeight: 740
    activeScene: startupScene

    Scene {
        id: startupScene

        width: 360
        height: 640

        Rectangle {
            anchors.fill: startupScene.gameWindowAnchorItem
            color: "#0F172A"
        }

        Text {
            anchors.centerIn: parent
            text: qsTr("KubeDrop")
            color: "#F8FAFC"
            font.pixelSize: 28
            font.bold: true
        }
    }
}
