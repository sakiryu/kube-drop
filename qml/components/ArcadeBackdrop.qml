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
            GradientStop { position: 1.0; color: Qt.alpha(Theme.neonMagenta, 0.14) }
        }
    }

    // Single lightweight Canvas for retro grid, pixel stars, and CRT scanlines
    Canvas {
        anchors.fill: parent
        renderTarget: Canvas.FramebufferObject

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            const ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            // Faint retro pixel grid
            ctx.globalAlpha = 0.42
            ctx.fillStyle = String(Theme.gridGlow)
            const colStep = width / 13
            for (let c = 1; c <= 12; ++c) {
                ctx.fillRect(Math.round(c * colStep), 0, 1, height)
            }
            const rowStep = height / 21
            for (let r = 1; r <= 20; ++r) {
                ctx.fillRect(0, Math.round(r * rowStep), width, 1)
            }

            // Scattered 2x2 pixel stars
            const stars = [
                { rx: 0.10, ry: 0.08, c: Theme.neonCyan },
                { rx: 0.86, ry: 0.12, c: Theme.neonMagenta },
                { rx: 0.22, ry: 0.26, c: Theme.neonYellow },
                { rx: 0.78, ry: 0.30, c: Theme.neonCyan },
                { rx: 0.07, ry: 0.52, c: Theme.neonViolet },
                { rx: 0.92, ry: 0.58, c: Theme.neonLime },
                { rx: 0.14, ry: 0.82, c: Theme.neonMagenta },
                { rx: 0.88, ry: 0.86, c: Theme.neonCyan }
            ]
            ctx.globalAlpha = 0.55
            for (let i = 0; i < stars.length; ++i) {
                ctx.fillStyle = String(stars[i].c)
                ctx.fillRect(Math.round(width * stars[i].rx), Math.round(height * stars[i].ry), 2, 2)
            }

            // Ultra-subtle CRT scanlines
            ctx.globalAlpha = 0.14
            ctx.fillStyle = "#000000"
            for (let y = 0; y < height; y += 4) {
                ctx.fillRect(0, y, width, 1)
            }
            ctx.globalAlpha = 1.0
        }
    }
}
