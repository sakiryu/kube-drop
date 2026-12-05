#include "BoardModel.h"

#include <QList>

namespace KubeDrop {

/*!
    \class KubeDrop::BoardModel
    \inmodule KubeDrop
    \brief Thin QAbstractListModel exposing the 10x20 board grid to QML.

    Each row represents one board cell in row-major order. Calling sync() composes
    locked blocks, the projected ghost piece, the active piece, and any rows
    currently clearing, emitting dataChanged() with exact role filters only for
    modified cell ranges.
*/

BoardModel::BoardModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int BoardModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return Board::CellCount;
}

QVariant BoardModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= Board::CellCount) {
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
    static const QHash<int, QByteArray> roles = {
        {PieceTypeRole, "pieceType"},
        {IsGhostRole, "isGhost"},
        {IsClearingRole, "isClearing"},
    };
    return roles;
}

/*!
    Recomputes the visible grid from \a board, \a activePiece, \a ghostY,
    \a showActive, and \a clearingRows, emitting dataChanged() only for
    contiguous ranges and roles that changed.
*/
void BoardModel::sync(const Board &board, const PieceState &activePiece, int ghostY,
                      bool showActive, const std::vector<int> &clearingRows)
{
    std::array<CellView, Board::CellCount> next{};

    // 1. Copy locked board cells.
    for (int row = 0; row < Board::Rows; ++row) {
        for (int col = 0; col < Board::Columns; ++col) {
            const int idx = row * Board::Columns + col;
            next[static_cast<std::size_t>(idx)].pieceType =
                static_cast<int>(board.cellAt(col, row));
        }
    }

    // 2. Flag rows currently animating a clear.
    for (int row : clearingRows) {
        if (row < 0 || row >= Board::Rows) {
            continue;
        }
        for (int col = 0; col < Board::Columns; ++col) {
            const int idx = row * Board::Columns + col;
            next[static_cast<std::size_t>(idx)].isClearing = true;
        }
    }

    // 3. Overlay ghost projection and active piece.
    if (showActive && activePiece.type != PieceType::None) {
        const int typeValue = static_cast<int>(activePiece.type);

        PieceState ghostPiece = activePiece;
        ghostPiece.y = ghostY;
        for (const CellOffset &cell : pieceCells(ghostPiece)) {
            if (cell.y >= 0 && cell.y < Board::Rows && cell.x >= 0 && cell.x < Board::Columns) {
                const int idx = cell.y * Board::Columns + cell.x;
                CellView &view = next[static_cast<std::size_t>(idx)];
                if (view.pieceType == 0) {
                    view.pieceType = typeValue;
                    view.isGhost = true;
                }
            }
        }

        for (const CellOffset &cell : pieceCells(activePiece)) {
            if (cell.y >= 0 && cell.y < Board::Rows && cell.x >= 0 && cell.x < Board::Columns) {
                const int idx = cell.y * Board::Columns + cell.x;
                CellView &view = next[static_cast<std::size_t>(idx)];
                view.pieceType = typeValue;
                view.isGhost = false;
            }
        }
    }

    // 4. Emit dataChanged only for contiguous modified spans and changed roles.
    auto emitSpan = [this](int start, int end, bool pieceChanged, bool ghostChanged,
                           bool clearChanged) {
        QList<int> changedRoles;
        changedRoles.reserve(3);
        if (pieceChanged) {
            changedRoles.append(PieceTypeRole);
        }
        if (ghostChanged) {
            changedRoles.append(IsGhostRole);
        }
        if (clearChanged) {
            changedRoles.append(IsClearingRole);
        }
        emit dataChanged(index(start), index(end), changedRoles);
    };

    int spanStart = -1;
    bool pieceChanged = false;
    bool ghostChanged = false;
    bool clearChanged = false;

    for (int i = 0; i < Board::CellCount; ++i) {
        const auto idx = static_cast<std::size_t>(i);
        if (next[idx] != m_cells[idx]) {
            if (spanStart < 0) {
                spanStart = i;
                pieceChanged = false;
                ghostChanged = false;
                clearChanged = false;
            }
            pieceChanged = pieceChanged || (next[idx].pieceType != m_cells[idx].pieceType);
            ghostChanged = ghostChanged || (next[idx].isGhost != m_cells[idx].isGhost);
            clearChanged = clearChanged || (next[idx].isClearing != m_cells[idx].isClearing);
            m_cells[idx] = next[idx];
        } else if (spanStart >= 0) {
            emitSpan(spanStart, i - 1, pieceChanged, ghostChanged, clearChanged);
            spanStart = -1;
        }
    }

    if (spanStart >= 0) {
        emitSpan(spanStart, Board::CellCount - 1, pieceChanged, ghostChanged, clearChanged);
    }
}

} // namespace KubeDrop
