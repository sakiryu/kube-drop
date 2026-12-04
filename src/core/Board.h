#pragma once

#include "Tetromino.h"

#include <array>
#include <vector>

namespace KubeDrop {

/*!
    \class KubeDrop::Board
    \brief Pure C++ 10x20 grid storing locked blocks and enforcing placement rules.

    Board has no Qt dependencies so all collision, locking, ghost-projection,
    and line-clearing rules remain deterministic and trivially unit-testable.
*/
class Board {
public:
    static constexpr int kColumns = 10;
    static constexpr int kRows = 20;
    static constexpr int kCellCount = kColumns * kRows;

    Board();

    void clear();

    PieceType cellAt(int col, int row) const;
    void setCell(int col, int row, PieceType type);

    bool isRowFull(int row) const;
    bool canPlace(const PieceState &piece) const;

    /*!
        Writes \a piece into the board. Returns \c true if all cells landed inside
        the visible grid, or \c false if any cell locked above the top boundary.
    */
    bool lockPiece(const PieceState &piece);

    std::vector<int> fullRows() const;
    int clearRows(const std::vector<int> &rows);

    int ghostY(const PieceState &piece) const;

private:
    static constexpr int indexOf(int col, int row) noexcept
    {
        return row * kColumns + col;
    }

    std::array<PieceType, kCellCount> m_cells{};
};

} // namespace KubeDrop
