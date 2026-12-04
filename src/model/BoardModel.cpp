#include "BoardModel.h"

namespace KubeDrop {

BoardModel::BoardModel(QObject *parent) : QAbstractListModel(parent) {}

int BoardModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return Board::kCellCount;
}

QVariant BoardModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= Board::kCellCount) {
        return {};
    }

    const CellView &cell = m_cells[static_cast<std::size_t>(index.row())];
    switch (role) {
    case PieceTypeRole:
        return cell.pieceType;
    case IsGhostRole:
        return cell.isGhost;
    case IsClearingRole:
        return cell.isClearing;
    default:
        return {};
    }
}

QHash<int, QByteArray> BoardModel::roleNames() const
{
    return {
        {PieceTypeRole, "pieceType"},
        {IsGhostRole, "isGhost"},
        {IsClearingRole, "isClearing"},
    };
}

void BoardModel::sync(const Board &board, const PieceState &activePiece, int ghostY,
                      bool showActive, const std::vector<int> &clearingRows)
{
    std::array<CellView, Board::kCellCount> next{};

    // 1. Copy locked board cells.
    for (int row = 0; row < Board::kRows; ++row) {
        for (int col = 0; col < Board::kColumns; ++col) {
            const int idx = row * Board::kColumns + col;
            next[static_cast<std::size_t>(idx)].pieceType =
                static_cast<int>(board.cellAt(col, row));
        }
    }

    // 2. Flag rows currently animating a clear.
    for (int row : clearingRows) {
        if (row < 0 || row >= Board::kRows) {
            continue;
        }
        for (int col = 0; col < Board::kColumns; ++col) {
            const int idx = row * Board::kColumns + col;
            next[static_cast<std::size_t>(idx)].isClearing = true;
        }
    }

    // 3. Overlay ghost projection and active piece.
    if (showActive && activePiece.type != PieceType::None) {
        const int typeValue = static_cast<int>(activePiece.type);

        PieceState ghostPiece = activePiece;
        ghostPiece.y = ghostY;
        for (const CellOffset &cell : pieceCells(ghostPiece)) {
            if (cell.y >= 0 && cell.y < Board::kRows && cell.x >= 0 && cell.x < Board::kColumns) {
                const int idx = cell.y * Board::kColumns + cell.x;
                CellView &view = next[static_cast<std::size_t>(idx)];
                if (view.pieceType == 0) {
                    view.pieceType = typeValue;
                    view.isGhost = true;
                }
            }
        }

        for (const CellOffset &cell : pieceCells(activePiece)) {
            if (cell.y >= 0 && cell.y < Board::kRows && cell.x >= 0 && cell.x < Board::kColumns) {
                const int idx = cell.y * Board::kColumns + cell.x;
                CellView &view = next[static_cast<std::size_t>(idx)];
                view.pieceType = typeValue;
                view.isGhost = false;
            }
        }
    }

    // 4. Emit dataChanged only for contiguous spans that actually changed.
    int spanStart = -1;
    for (int i = 0; i < Board::kCellCount; ++i) {
        const auto idx = static_cast<std::size_t>(i);
        if (next[idx] != m_cells[idx]) {
            m_cells[idx] = next[idx];
            if (spanStart < 0) {
                spanStart = i;
            }
        } else if (spanStart >= 0) {
            emit dataChanged(index(spanStart), index(i - 1));
            spanStart = -1;
        }
    }
    if (spanStart >= 0) {
        emit dataChanged(index(spanStart), index(Board::kCellCount - 1));
    }
}

} // namespace KubeDrop
