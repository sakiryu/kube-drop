pragma ComponentBehavior: Bound
import QtQuick
import KubeDropUI

Item {
    id: root

    readonly property int gridCols: 13
    readonly property int gridRows: 21

    // Background gradient
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Style.bgTop }
            GradientStop { position: 0.55; color: Style.bgMid }
            GradientStop { position: 1.0; color: Style.bgBottom }
        }
    }

    // Bottom horizon tint
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: parent.height * 0.28
        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.alpha(Style.neonMagenta, 0.14) }
        }
    }

    // Vertical background grid lines
    Repeater {
        model: root.gridCols - 1

        delegate: Rectangle {
            required property int index

            x: Math.round((index + 1) * root.width / root.gridCols)
            y: 0
            width: 1
            height: root.height
            color: Qt.alpha(Style.gridGlow, 0.42)
        }
    }

    // Horizontal background grid lines
    Repeater {
        model: root.gridRows - 1

        delegate: Rectangle {
            required property int index

            x: 0
            y: Math.round((index + 1) * root.height / root.gridRows)
            width: root.width
            height: 1
            color: Qt.alpha(Style.gridGlow, 0.42)
        }
    }

    // 2x2 pixel stars
    Repeater {
        model: [
            { xRatio: 0.10, yRatio: 0.08, color: Style.neonCyan },
            { xRatio: 0.86, yRatio: 0.12, color: Style.neonMagenta },
            { xRatio: 0.22, yRatio: 0.26, color: Style.neonYellow },
            { xRatio: 0.78, yRatio: 0.30, color: Style.neonCyan },
            { xRatio: 0.07, yRatio: 0.52, color: Style.neonViolet },
            { xRatio: 0.92, yRatio: 0.58, color: Style.neonLime },
            { xRatio: 0.14, yRatio: 0.82, color: Style.neonMagenta },
            { xRatio: 0.88, yRatio: 0.86, color: Style.neonCyan }
        ]

        delegate: Rectangle {
            required property var modelData

            x: Math.round(root.width * modelData.xRatio)
            y: Math.round(root.height * modelData.yRatio)
            width: 2
            height: 2
            color: modelData.color
            opacity: 0.55
        }
    }

    // GPU-tiled 4x4 CRT scanlines backed by BlockImageProvider
    Image {
        id: scanlineOverlay

        objectName: "scanlineOverlay"
        anchors.fill: parent
        source: "image://blocks/scanline"
        sourceSize: Qt.size(4, 4)
        fillMode: Image.Tile
        asynchronous: false
        smooth: false
        mipmap: false
        cache: true
    }
}
