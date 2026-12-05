pragma Singleton
import QtQuick

QtObject {
    id: root

    // Core palette (modern dark arcade slate)
    readonly property color bgTop: "#0B1120"
    readonly property color bgBottom: "#111B2E"
    readonly property color surface: "#162136"
    readonly property color surfacePressed: "#1E2D47"
    readonly property color surfaceBorder: "#293954"
    readonly property color boardBg: "#090F1D"
    readonly property color boardBorder: "#334766"
    readonly property color emptyCell: "#10192B"
    readonly property color emptyCellBorder: "#19253B"

    readonly property color textPrimary: "#F8FAFC"
    readonly property color textSecondary: "#CBD5E1"
    readonly property color textMuted: "#7E90AC"

    readonly property color accent: "#38BDF8"
    readonly property color accentPressed: "#0EA5E9"
    readonly property color accentWarm: "#FBBF24"
    readonly property color success: "#4ADE80"
    readonly property color danger: "#FB7185"

    // Layout tokens
    readonly property int radiusSmall: 4
    readonly property int radiusMedium: 10
    readonly property int radiusLarge: 14

    function pieceColor(pieceType: int): color {
        switch (pieceType) {
        case 1: return "#22D3EE" // I - Cyan
        case 2: return "#FACC15" // O - Amber
        case 3: return "#C084FC" // T - Violet
        case 4: return "#4ADE80" // S - Emerald
        case 5: return "#FB7185" // Z - Coral
        case 6: return "#60A5FA" // J - Cobalt
        case 7: return "#FB923C" // L - Tangerine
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
