#pragma once

#include "core/Board.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <array>
#include <vector>

namespace KubeDrop {

/*!
    \class KubeDrop::BoardModel
    \brief Thin QAbstractListModel exposing the 10x20 board state to QML.

    Each item represents one cell in row-major order. Calls to sync() compose
    locked blocks, the projected ghost piece, the active piece, and any rows
    currently flashing for clear, emitting dataChanged() only for modified cells.
*/
class BoardModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("BoardModel is owned and exposed by Engine.")

public:
    enum Role { PieceTypeRole = Qt::UserRole + 1, IsGhostRole, IsClearingRole };

    explicit BoardModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void sync(const Board &board, const PieceState &activePiece, int ghostY, bool showActive,
              const std::vector<int> &clearingRows);

private:
    struct CellView {
        int pieceType = 0;
        bool isGhost = false;
        bool isClearing = false;

        bool operator!=(const CellView &other) const noexcept
        {
            return pieceType != other.pieceType || isGhost != other.isGhost ||
                   isClearing != other.isClearing;
        }
    };

    std::array<CellView, Board::kCellCount> m_cells{};
};

} // namespace KubeDrop
