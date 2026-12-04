#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace KubeDrop {

enum class PieceType : std::uint8_t { None = 0, I = 1, O = 2, T = 3, S = 4, Z = 5, J = 6, L = 7 };

inline constexpr int kPieceTypeCount = 7;
inline constexpr int kRotationCount = 4;

struct CellOffset {
    int x = 0;
    int y = 0;
};

using ShapeCells = std::array<CellOffset, 4>;
using KickOffsets = std::array<CellOffset, 5>;

struct PieceState {
    PieceType type = PieceType::None;
    int rotation = 0;
    int x = 0;
    int y = 0;
};

constexpr int normalizeRotation(int rotation) noexcept
{
    return ((rotation % kRotationCount) + kRotationCount) % kRotationCount;
}

/*!
    Returns the four local cell offsets for \a type at \a rotation (0..3)
    following the Super Rotation System (SRS) in +y-down screen coordinates.
*/
constexpr ShapeCells pieceShape(PieceType type, int rotation) noexcept
{
    // Indexed by (static_cast<int>(type) - 1) and rotation [0..3].
    constexpr std::array<std::array<ShapeCells, kRotationCount>, kPieceTypeCount> kShapes = {{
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
    if (index < 0 || index >= kPieceTypeCount) {
        return {};
    }
    return kShapes[static_cast<std::size_t>(index)]
                  [static_cast<std::size_t>(normalizeRotation(rotation))];
}

/*!
    Returns the four absolute board coordinates occupied by \a piece.
*/
constexpr ShapeCells pieceCells(const PieceState &piece) noexcept
{
    ShapeCells cells = pieceShape(piece.type, piece.rotation);
    for (CellOffset &cell : cells) {
        cell.x += piece.x;
        cell.y += piece.y;
    }
    return cells;
}

/*!
    Returns the default spawn state for \a type at the top-center of a 10-column board.
*/
constexpr PieceState spawnPiece(PieceType type) noexcept
{
    const int spawnY = (type == PieceType::I) ? -1 : 0;
    return PieceState{type, 0, 3, spawnY};
}

/*!
    Returns the five SRS wall-kick candidate offsets for rotating \a type
    from \a fromRotation to \a toRotation (+y-down coordinates).
*/
constexpr KickOffsets wallKicks(PieceType type, int fromRotation, int toRotation) noexcept
{
    constexpr KickOffsets kNoKick = {{{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}};
    if (type == PieceType::None || type == PieceType::O) {
        return kNoKick;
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
        return kNoKick;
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

    return kNoKick;
}

} // namespace KubeDrop
