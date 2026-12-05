pragma Singleton
import QtQuick

QtObject {
    id: root

    // Tactile Toy-Tech palette (warm matte hardware chassis + crisp carbon ink)
    readonly property color chassis: "#F2ECE0"
    readonly property color chassisLight: "#FBF8F1"
    readonly property color chassisInset: "#E4DCD0"
    readonly property color ink: "#1A1816"
    readonly property color inkSoft: "#5E5850"
    readonly property color inkLight: "#8F877C"

    // Recessed charcoal playfield & LCD telemetry displays
    readonly property color screen: "#1C1B18"
    readonly property color screenBorder: "#1A1816"
    readonly property color screenDot: "#36332D"
    readonly property color screenText: "#F5F0E6"
    readonly property color screenMuted: "#8E877B"

    // Signature industrial accents
    readonly property color vermilion: "#FF4F24"
    readonly property color vermilionSoft: "#FFD8CE"
    readonly property color mustard: "#F5B82E"
    readonly property color cobalt: "#2A62FF"
    readonly property color sage: "#20A464"
    readonly property color coral: "#E84848"

    // Radii
    readonly property int radiusSmall: 4
    readonly property int radiusMedium: 8
    readonly property int radiusLarge: 12

    // Bold matte Bauhaus toy-block palette
    function pieceColor(pieceType: int): color {
        switch (pieceType) {
        case 1: return "#00A7C4" // I - Cerulean
        case 2: return "#F5B82E" // O - Bauhaus Yellow
        case 3: return "#8B5CF6" // T - Plum Violet
        case 4: return "#20B46A" // S - Kelly Mint
        case 5: return "#F04E4E" // Z - Coral Red
        case 6: return "#2B6BFF" // J - Cobalt Blue
        case 7: return "#FF7A1A" // L - Tangerine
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
