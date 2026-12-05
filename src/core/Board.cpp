#include "Board.h"

#include <array>

namespace KubeDrop {

/*!
    \class KubeDrop::Board
    \inmodule KubeDrop
    \brief Pure C++ 10x20 grid storing locked blocks and enforcing placement rules.

    Board has no Qt dependencies so collision checks, locking, ghost projection,
    and line-clearing rules remain deterministic and trivially unit-testable.
*/

/*!
    Resets every cell on the board to PieceType::None.
*/
void Board::clear()
{
    m_cells.fill(PieceType::None);
}

/*!
    Returns the piece type stored at (\a col, \a row), or PieceType::None if out of bounds.
*/
PieceType Board::cellAt(int col, int row) const
{
    if (col < 0 || col >= Columns || row < 0 || row >= Rows) {
        return PieceType::None;
    }
    return m_cells[static_cast<std::size_t>(indexOf(col, row))];
}

/*!
    Writes \a type into (\a col, \a row) when the coordinates are within bounds.
*/
void Board::setCell(int col, int row, PieceType type)
{
    if (col < 0 || col >= Columns || row < 0 || row >= Rows) {
        return;
    }
    m_cells[static_cast<std::size_t>(indexOf(col, row))] = type;
}

/*!
    Returns \c true if every column in \a row contains a locked block.
*/
bool Board::isRowFull(int row) const
{
    if (row < 0 || row >= Rows) {
        return false;
    }
    for (int col = 0; col < Columns; ++col) {
        if (cellAt(col, row) == PieceType::None) {
            return false;
        }
    }
    return true;
}

/*!
    Returns \c true if \a piece fits without leaving the left/right/bottom walls
    or colliding with locked blocks. Cells above row 0 are permitted during spawn
    and rotation.
*/
bool Board::canPlace(const PieceState &piece) const
{
    if (piece.type == PieceType::None) {
        return false;
    }

    const ShapeCells cells = pieceCells(piece);
    for (const CellOffset &cell : cells) {
        if (cell.x < 0 || cell.x >= Columns || cell.y >= Rows) {
            return false;
        }
        if (cell.y >= 0 && cellAt(cell.x, cell.y) != PieceType::None) {
            return false;
        }
    }
    return true;
}

/*!
    Locks \a piece into the board. Returns \c true if all cells landed within the
    visible grid, or \c false if \a piece is empty or any cell locked above row 0.
*/
bool Board::lockPiece(const PieceState &piece)
{
    if (piece.type == PieceType::None) {
        return false;
    }

    bool fullyInside = true;
    const ShapeCells cells = pieceCells(piece);
    for (const CellOffset &cell : cells) {
        if (cell.y < 0) {
            fullyInside = false;
            continue;
        }
        setCell(cell.x, cell.y, piece.type);
    }
    return fullyInside;
}

/*!
    Returns a sorted list (top to bottom) of all completely filled row indices.
*/
std::vector<int> Board::fullRows() const
{
    std::vector<int> rows;
    rows.reserve(4);
    for (int row = 0; row < Rows; ++row) {
        if (isRowFull(row)) {
            rows.push_back(row);
        }
    }
    return rows;
}

/*!
    Clears the unique valid indices listed in \a rows, shifts upper rows downward,
    and returns the number of cleared rows.
*/
int Board::clearRows(const std::vector<int> &rows)
{
    if (rows.empty()) {
        return 0;
    }

    std::array<bool, Rows> toRemove{};
    int clearedCount = 0;
    for (int row : rows) {
        if (row >= 0 && row < Rows && !toRemove[static_cast<std::size_t>(row)]) {
            toRemove[static_cast<std::size_t>(row)] = true;
            ++clearedCount;
        }
    }

    if (clearedCount == 0) {
        return 0;
    }

    int writeRow = Rows - 1;
    for (int readRow = Rows - 1; readRow >= 0; --readRow) {
        if (toRemove[static_cast<std::size_t>(readRow)]) {
            continue;
        }
        if (writeRow != readRow) {
            for (int col = 0; col < Columns; ++col) {
                setCell(col, writeRow, cellAt(col, readRow));
            }
        }
        --writeRow;
    }

    for (int row = writeRow; row >= 0; --row) {
        for (int col = 0; col < Columns; ++col) {
            setCell(col, row, PieceType::None);
        }
    }

    return clearedCount;
}

/*!
    Returns \c true if at least one locked block sits above an empty cell in its
    column and can fall when Gravity Pulse is triggered.
*/
bool Board::canCascade() const
{
    for (int col = 0; col < Columns; ++col) {
        bool sawEmpty = false;
        for (int row = Rows - 1; row >= 0; --row) {
            if (cellAt(col, row) == PieceType::None) {
                sawEmpty = true;
            } else if (sawEmpty) {
                return true;
            }
        }
    }
    return false;
}

/*!
    Collapses every locked block straight down within its column to fill all gaps
    below it. Returns the number of blocks that moved downward.
*/
int Board::applyGravityCascade()
{
    int movedCount = 0;
    for (int col = 0; col < Columns; ++col) {
        int writeRow = Rows - 1;
        for (int readRow = Rows - 1; readRow >= 0; --readRow) {
            const PieceType cell = cellAt(col, readRow);
            if (cell == PieceType::None) {
                continue;
            }
            if (writeRow != readRow) {
                setCell(col, writeRow, cell);
                setCell(col, readRow, PieceType::None);
                ++movedCount;
            }
            --writeRow;
        }
    }
    return movedCount;
}

/*!
    Returns the lowest valid row coordinate where \a piece can drop vertically.
*/
int Board::ghostY(const PieceState &piece) const
{
    if (!canPlace(piece)) {
        return piece.y;
    }

    PieceState candidate = piece;
    while (true) {
        PieceState next = candidate;
        ++next.y;
        if (!canPlace(next)) {
            return candidate.y;
        }
        candidate = next;
    }
}

} // namespace KubeDrop
