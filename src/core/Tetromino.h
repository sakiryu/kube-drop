#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace KubeDrop {

enum class PieceType : std::uint8_t { None = 0, I = 1, O = 2, T = 3, S = 4, Z = 5, J = 6, L = 7 };

inline constexpr int PieceTypeCount = 7;
inline constexpr int RotationCount = 4;

struct CellOffset
{
    int x = 0;
    int y = 0;
};

using ShapeCells = std::array<CellOffset, 4>;
using KickOffsets = std::array<CellOffset, 5>;

struct PieceState
{
    PieceType type = PieceType::None;
    int rotation = 0;
    int x = 0;
    int y = 0;
};

constexpr int normalizeRotation(int rotation) noexcept
{
    return ((rotation % RotationCount) + RotationCount) % RotationCount;
}

// Returns the four local SRS cell offsets for type at rotation (0..3) in +y-down coordinates.
constexpr ShapeCells pieceShape(PieceType type, int rotation) noexcept
{
    constexpr std::array<std::array<ShapeCells, RotationCount>, PieceTypeCount> Shapes = {{
        // I
        {{
            {{{0, 1}, {1, 1}, {2, 1}, {3, 1}}},
            {{{2, 0}, {2, 1}, {2, 2}, {2, 3}}},
            {{{0, 2}, {1, 2}, {2, 2}, {3, 2}}},
            {{{1, 0}, {1, 1}, {1, 2}, {1, 3}}},
        }},
        // O
        {{
            {{{1, 0}, {2, 0}, {1, 1}, {2, 1}}},
            {{{1, 0}, {2, 0}, {1, 1}, {2, 1}}},
            {{{1, 0}, {2, 0}, {1, 1}, {2, 1}}},
            {{{1, 0}, {2, 0}, {1, 1}, {2, 1}}},
        }},
        // T
        {{
            {{{1, 0}, {0, 1}, {1, 1}, {2, 1}}},
            {{{1, 0}, {1, 1}, {2, 1}, {1, 2}}},
            {{{0, 1}, {1, 1}, {2, 1}, {1, 2}}},
            {{{1, 0}, {0, 1}, {1, 1}, {1, 2}}},
        }},
        // S
        {{
            {{{1, 0}, {2, 0}, {0, 1}, {1, 1}}},
            {{{1, 0}, {1, 1}, {2, 1}, {2, 2}}},
            {{{1, 1}, {2, 1}, {0, 2}, {1, 2}}},
            {{{0, 0}, {0, 1}, {1, 1}, {1, 2}}},
        }},
        // Z
        {{
            {{{0, 0}, {1, 0}, {1, 1}, {2, 1}}},
            {{{2, 0}, {1, 1}, {2, 1}, {1, 2}}},
            {{{0, 1}, {1, 1}, {1, 2}, {2, 2}}},
            {{{1, 0}, {0, 1}, {1, 1}, {0, 2}}},
        }},
        // J
        {{
            {{{0, 0}, {0, 1}, {1, 1}, {2, 1}}},
            {{{1, 0}, {2, 0}, {1, 1}, {1, 2}}},
            {{{0, 1}, {1, 1}, {2, 1}, {2, 2}}},
            {{{1, 0}, {1, 1}, {0, 2}, {1, 2}}},
        }},
        // L
        {{
            {{{2, 0}, {0, 1}, {1, 1}, {2, 1}}},
            {{{1, 0}, {1, 1}, {1, 2}, {2, 2}}},
            {{{0, 1}, {1, 1}, {2, 1}, {0, 2}}},
            {{{0, 0}, {1, 0}, {1, 1}, {1, 2}}},
        }},
    }};

    const int index = static_cast<int>(type) - 1;
    if (index < 0 || index >= PieceTypeCount) {
        return {};
    }
    return Shapes[static_cast<std::size_t>(index)]
                 [static_cast<std::size_t>(normalizeRotation(rotation))];
}

// Returns the four absolute board coordinates occupied by piece.
constexpr ShapeCells pieceCells(const PieceState &piece) noexcept
{
    ShapeCells cells = pieceShape(piece.type, piece.rotation);
    for (CellOffset &cell : cells) {
        cell.x += piece.x;
        cell.y += piece.y;
    }
    return cells;
}

// Returns the default top-center spawn state for a 10-column board.
constexpr PieceState spawnPiece(PieceType type) noexcept
{
    const int spawnY = (type == PieceType::I) ? -1 : 0;
    return PieceState{type, 0, 3, spawnY};
}

// Returns the five SRS wall-kick candidate offsets for rotating type from fromRotation to
// toRotation.
constexpr KickOffsets wallKicks(PieceType type, int fromRotation, int toRotation) noexcept
{
    constexpr KickOffsets NoKick = {{{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}};
    if (type == PieceType::None || type == PieceType::O) {
        return NoKick;
    }

    const int from = normalizeRotation(fromRotation);
    const int to = normalizeRotation(toRotation);

    if (type == PieceType::I) {
        if ((from == 0 && to == 1) || (from == 3 && to == 2)) {
            return {{{0, 0}, {-2, 0}, {1, 0}, {-2, 1}, {1, -2}}};
        }
        if ((from == 1 && to == 0) || (from == 2 && to == 3)) {
            return {{{0, 0}, {2, 0}, {-1, 0}, {2, -1}, {-1, 2}}};
        }
        if ((from == 1 && to == 2) || (from == 0 && to == 3)) {
            return {{{0, 0}, {-1, 0}, {2, 0}, {-1, -2}, {2, 1}}};
        }
        if ((from == 2 && to == 1) || (from == 3 && to == 0)) {
            return {{{0, 0}, {1, 0}, {-2, 0}, {1, 2}, {-2, -1}}};
        }
        return NoKick;
    }

    // J, L, S, T, Z pieces share the standard 3x3 SRS kick table.
    if ((from == 0 && to == 1) || (from == 2 && to == 1)) {
        return {{{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}}};
    }
    if ((from == 1 && to == 0) || (from == 1 && to == 2)) {
        return {{{0, 0}, {1, 0}, {1, 1}, {0, -2}, {1, -2}}};
    }
    if ((from == 2 && to == 3) || (from == 0 && to == 3)) {
        return {{{0, 0}, {1, 0}, {1, -1}, {0, 2}, {1, 2}}};
    }
    if ((from == 3 && to == 2) || (from == 3 && to == 0)) {
        return {{{0, 0}, {-1, 0}, {-1, 1}, {0, -2}, {-1, -2}}};
    }

    return NoKick;
}

} // namespace KubeDrop
