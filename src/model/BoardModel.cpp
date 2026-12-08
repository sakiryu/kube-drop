#include "BoardModel.h"

#include <QList>

#include <algorithm>
#include <span>

namespace KubeDrop {

/*!
    \class KubeDrop::BoardModel
    \inmodule KubeDrop
    \inheaderfile BoardModel.h
    \brief Thin QAbstractListModel exposing the 10x20 board grid to QML.

    Each row represents one board cell in row-major order. Calling sync() composes
    locked blocks, the projected ghost piece, the active piece, and any rows
    currently clearing, emitting dataChanged() with exact role filters only for
    modified cell ranges.
*/

/*!
    \enum KubeDrop::BoardModel::Role

    Item data roles exposed to QML delegates via roleNames().

    \value PieceTypeRole Numeric piece identifier (\c 0 for empty, \c 1..7 for tetrominoes), exposed as \c pieceType.
    \value IsGhostRole \c true when the cell belongs to the projected landing ghost, exposed as \c isGhost.
    \value IsClearingRole \c true while the cell's row is flashing during a line clear, exposed as \c isClearing.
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

    const CellView &cell = m_cells[index.row()];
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
    std::ranges::transform(board.cells(), next.begin(), [](PieceType type) {
        return CellView{pieceId(type), false, false};
    });

    // 2. Flag rows currently animating a clear.
    for (int row : clearingRows) {
        if (row < 0 || row >= Board::Rows) {
            continue;
        }
        for (CellView &cell : std::span(next).subspan(row * Board::Columns, Board::Columns)) {
            cell.isClearing = true;
        }
    }

    // 3. Overlay projected ghost piece and active piece.
    if (activePiece.type != PieceType::None) {
        const int typeValue = pieceId(activePiece.type);
        auto overlayPiece = [&next, typeValue](const PieceState &piece, bool asGhost) {
            for (const CellOffset &cell : pieceCells(piece)) {
                if (cell.y < 0 || cell.y >= Board::Rows || cell.x < 0 || cell.x >= Board::Columns) {
                    continue;
                }
                CellView &view = next[cell.y * Board::Columns + cell.x];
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
    int i = 0;
    while (i < Board::CellCount) {
        if (next[i] == m_cells[i]) {
            ++i;
            continue;
        }

        const int spanStart = i;
        bool pieceChanged = false;
        bool ghostChanged = false;
        bool clearChanged = false;

        while (i < Board::CellCount && next[i] != m_cells[i]) {
            pieceChanged = pieceChanged || (next[i].pieceType != m_cells[i].pieceType);
            ghostChanged = ghostChanged || (next[i].isGhost != m_cells[i].isGhost);
            clearChanged = clearChanged || (next[i].isClearing != m_cells[i].isClearing);
            m_cells[i] = next[i];
            ++i;
        }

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
    }
}

} // namespace KubeDrop
