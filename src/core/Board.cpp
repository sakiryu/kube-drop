#include "Board.h"

#include <algorithm>
#include <array>

namespace KubeDrop {

Board::Board()
{
    clear();
}

void Board::clear()
{
    m_cells.fill(PieceType::None);
}

PieceType Board::cellAt(int col, int row) const
{
    if (col < 0 || col >= kColumns || row < 0 || row >= kRows) {
        return PieceType::None;
    }
    return m_cells[static_cast<std::size_t>(indexOf(col, row))];
}

void Board::setCell(int col, int row, PieceType type)
{
    if (col < 0 || col >= kColumns || row < 0 || row >= kRows) {
        return;
    }
    m_cells[static_cast<std::size_t>(indexOf(col, row))] = type;
}

bool Board::isRowFull(int row) const
{
    if (row < 0 || row >= kRows) {
        return false;
    }
    for (int col = 0; col < kColumns; ++col) {
        if (cellAt(col, row) == PieceType::None) {
            return false;
        }
    }
    return true;
}

bool Board::canPlace(const PieceState &piece) const
{
    if (piece.type == PieceType::None) {
        return false;
    }

    const ShapeCells cells = pieceCells(piece);
    for (const CellOffset &cell : cells) {
        if (cell.x < 0 || cell.x >= kColumns || cell.y >= kRows) {
            return false;
        }
        // Cells above the skyline (y < 0) are permitted while spawning/rotating.
        if (cell.y >= 0 && cellAt(cell.x, cell.y) != PieceType::None) {
            return false;
        }
    }
    return true;
}

bool Board::lockPiece(const PieceState &piece)
{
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

std::vector<int> Board::fullRows() const
{
    std::vector<int> rows;
    rows.reserve(4);
    for (int row = 0; row < kRows; ++row) {
        if (isRowFull(row)) {
            rows.push_back(row);
        }
    }
    return rows;
}

int Board::clearRows(const std::vector<int> &rows)
{
    if (rows.empty()) {
        return 0;
    }

    std::array<bool, kRows> toRemove{};
    int clearedCount = 0;
    for (int row : rows) {
        if (row >= 0 && row < kRows && !toRemove[static_cast<std::size_t>(row)]) {
            toRemove[static_cast<std::size_t>(row)] = true;
            ++clearedCount;
        }
    }

    if (clearedCount == 0) {
        return 0;
    }

    int writeRow = kRows - 1;
    for (int readRow = kRows - 1; readRow >= 0; --readRow) {
        if (toRemove[static_cast<std::size_t>(readRow)]) {
            continue;
        }
        if (writeRow != readRow) {
            for (int col = 0; col < kColumns; ++col) {
                setCell(col, writeRow, cellAt(col, readRow));
            }
        }
        --writeRow;
    }

    for (int row = writeRow; row >= 0; --row) {
        for (int col = 0; col < kColumns; ++col) {
            setCell(col, row, PieceType::None);
        }
    }

    return clearedCount;
}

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
