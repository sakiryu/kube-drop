pragma Singleton
import QtQuick

QtObject {
    id: root

    // Bundled retro pixel fonts (loaded via QFontDatabase in main.cpp)
    readonly property string fontDisplay: "Press Start 2P"
    readonly property string fontPixel: "Silkscreen"

    // Midnight CRT cabinet palette
    readonly property color bgTop: "#080316"
    readonly property color bgMid: "#13082E"
    readonly property color bgBottom: "#09041A"
    readonly property color panelBg: "#12092B"
    readonly property color panelInset: "#0B051C"
    readonly property color panelBorder: "#442B82"
    readonly property color wellBg: "#060212"
    readonly property color wellDot: "#24144A"
    readonly property color gridGlow: "#261252"

    // Phosphor text hierarchy
    readonly property color textPrimary: "#F5F2FF"
    readonly property color textSecondary: "#C5B8E8"
    readonly property color textMuted: "#8470B5"

    // Classic arcade neon accents
    readonly property color neonCyan: "#00F5FF"
    readonly property color neonMagenta: "#FF2A85"
    readonly property color neonYellow: "#FFE600"
    readonly property color neonLime: "#39FF88"
    readonly property color neonViolet: "#B967FF"
    readonly property color deepShadow: "#04010C"

    // 8-bit neon jewel tetromino palette
    function pieceColor(pieceType: int): color {
        switch (pieceType) {
        case 1: return "#00F0FF" // I - Electric Cyan
        case 2: return "#FFE600" // O - Arcade Gold
        case 3: return "#C44DFF" // T - Synth Violet
        case 4: return "#39FF88" // S - Phosphor Lime
        case 5: return "#FF2A6D" // Z - Hot Magenta-Red
        case 6: return "#3B82FF" // J - Arcade Cobalt
        case 7: return "#FF8C00" // L - Retro Tangerine
        default: return "transparent"
        }
    }

    // Centered local preview offsets inside a 4x2 bounding grid.
    function previewCells(pieceType: int): var {
        switch (pieceType) {
        case 1: return [{x: 0, y: 0.5}, {x: 1, y: 0.5}, {x: 2, y: 0.5}, {x: 3, y: 0.5}]
        case 2: return [{x: 1, y: 0}, {x: 2, y: 0}, {x: 1, y: 1}, {x: 2, y: 1}]
        case 3: return [{x: 1.5, y: 0}, {x: 0.5, y: 1}, {x: 1.5, y: 1}, {x: 2.5, y: 1}]
        case 4: return [{x: 1.5, y: 0}, {x: 2.5, y: 0}, {x: 0.5, y: 1}, {x: 1.5, y: 1}]
        case 5: return [{x: 0.5, y: 0}, {x: 1.5, y: 0}, {x: 1.5, y: 1}, {x: 2.5, y: 1}]
        case 6: return [{x: 0.5, y: 0}, {x: 0.5, y: 1}, {x: 1.5, y: 1}, {x: 2.5, y: 1}]
        case 7: return [{x: 2.5, y: 0}, {x: 0.5, y: 1}, {x: 1.5, y: 1}, {x: 2.5, y: 1}]
        default: return []
        }
    }

    function formatTime(ms: int): string {
        if (ms <= 0) {
            return "00:00.0"
        }
        const totalTenths = Math.floor(ms / 100)
        const tenths = totalTenths % 10
        const totalSeconds = Math.floor(totalTenths / 10)
        const seconds = totalSeconds % 60
        const minutes = Math.floor(totalSeconds / 60)
        const mm = minutes < 10 ? "0" + minutes : "" + minutes
        const ss = seconds < 10 ? "0" + seconds : "" + seconds
        return mm + ":" + ss + "." + tenths
    }
}
