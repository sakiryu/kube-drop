#pragma once

#include "Tetromino.h"

#include <array>
#include <span>
#include <vector>

namespace KubeDrop {

class Board
{
public:
    static constexpr int Columns = 10;
    static constexpr int Rows = 20;
    static constexpr int CellCount = Columns * Rows;

    Board() = default;

    void clear();

    std::span<const PieceType, CellCount> cells() const noexcept;
    PieceType cellAt(int col, int row) const;
    void setCell(int col, int row, PieceType type);

    bool isRowFull(int row) const;
    bool canPlace(const PieceState &piece) const;
    bool lockPiece(const PieceState &piece);

    std::vector<int> fullRows() const;
    int clearRows(const std::vector<int> &rows);
    bool canCascade() const;
    int applyGravityCascade();

    int ghostY(const PieceState &piece) const;

private:
    static constexpr int indexOf(int col, int row) noexcept
    {
        return row * Columns + col;
    }

    std::span<PieceType, Columns> rowSpan(int row) noexcept;
    std::span<const PieceType, Columns> rowSpan(int row) const noexcept;

    std::array<PieceType, CellCount> m_cells{};
};

} // namespace KubeDrop
