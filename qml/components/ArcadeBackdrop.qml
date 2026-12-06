pragma ComponentBehavior: Bound
import QtQuick
import KubeDropUI

Item {
    id: root

    // Deep midnight synth-arcade gradient
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.bgTop }
            GradientStop { position: 0.55; color: Theme.bgMid }
            GradientStop { position: 1.0; color: Theme.bgBottom }
        }
    }

    // Subtle synthwave neon horizon glow along bottom edge
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: parent.height * 0.28
        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(Theme.neonMagenta.r, Theme.neonMagenta.g, Theme.neonMagenta.b, 0.14) }
        }
    }

    // Faint retro pixel grid lines (vertical + horizontal)
    Repeater {
        model: 12

        delegate: Rectangle {
            required property int index

            x: (index + 1) * (root.width / 13)
            y: 0
            width: 1
            height: root.height
            color: Theme.gridGlow
            opacity: 0.45
        }
    }

    Repeater {
        model: 20

        delegate: Rectangle {
            required property int index

            x: 0
            y: (index + 1) * (root.height / 21)
            width: root.width
            height: 1
            color: Theme.gridGlow
            opacity: 0.38
        }
    }

    // Scattered 2x2 pixel stars for subtle nostalgic atmosphere
    Repeater {
        model: [
            { rx: 0.10, ry: 0.08, c: "#00F5FF" },
            { rx: 0.86, ry: 0.12, c: "#FF2A85" },
            { rx: 0.22, ry: 0.26, c: "#FFE600" },
            { rx: 0.78, ry: 0.30, c: "#00F5FF" },
            { rx: 0.07, ry: 0.52, c: "#B967FF" },
            { rx: 0.92, ry: 0.58, c: "#39FF88" },
            { rx: 0.14, ry: 0.82, c: "#FF2A85" },
            { rx: 0.88, ry: 0.86, c: "#00F5FF" }
        ]

        delegate: Rectangle {
            required property var modelData

            x: root.width * modelData.rx
            y: root.height * modelData.ry
            width: 2
            height: 2
            color: modelData.c
            opacity: 0.55
        }
    }

    // Ultra-subtle CRT scanline texture
    Repeater {
        model: Math.ceil(root.height / 4)

        delegate: Rectangle {
            required property int index

            x: 0
            y: index * 4
            width: root.width
            height: 1
            color: "#000000"
            opacity: 0.14
        }
    }
}
