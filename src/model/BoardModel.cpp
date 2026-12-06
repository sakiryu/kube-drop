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
    return parent.isValid() ? 0 : Board::CellCount;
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
    Recomputes the visible grid from \a board, \a activePiece (skipped when
    PieceType::None), and \a clearingRows, emitting dataChanged() only for
    contiguous ranges and roles that changed.
*/
void BoardModel::sync(const Board &board, const PieceState &activePiece,
                      const std::vector<int> &clearingRows)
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

    // 3. Overlay projected ghost piece and active piece.
    if (activePiece.type != PieceType::None) {
        const int typeValue = static_cast<int>(activePiece.type);
        auto overlayPiece = [&next, typeValue](const PieceState &piece, bool asGhost) {
            for (const CellOffset &cell : pieceCells(piece)) {
                if (cell.y < 0 || cell.y >= Board::Rows || cell.x < 0 || cell.x >= Board::Columns) {
                    continue;
                }
                CellView &view = next[static_cast<std::size_t>(cell.y * Board::Columns + cell.x)];
                if (!asGhost || view.pieceType == 0) {
                    view.pieceType = typeValue;
                    view.isGhost = asGhost;
                }
            }
        };

        PieceState ghostPiece = activePiece;
        ghostPiece.y = board.ghostY(activePiece);
        overlayPiece(ghostPiece, true);
        overlayPiece(activePiece, false);
    }

    // 4. Emit dataChanged only for contiguous modified spans and changed roles.
    int spanStart = -1;
    bool pieceChanged = false;
    bool ghostChanged = false;
    bool clearChanged = false;

    for (int i = 0; i <= Board::CellCount; ++i) {
        const bool changed = (i < Board::CellCount) && (next[static_cast<std::size_t>(i)] !=
                                                        m_cells[static_cast<std::size_t>(i)]);
        if (changed) {
            const auto idx = static_cast<std::size_t>(i);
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
            emit dataChanged(index(spanStart), index(i - 1), changedRoles);
            spanStart = -1;
        }
    }
}

} // namespace KubeDrop
