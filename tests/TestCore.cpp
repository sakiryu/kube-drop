#include "core/Board.h"
#include "core/Tetromino.h"

#include <QtTest/QtTest>

using namespace KubeDrop;

class TestCore : public QObject {
    Q_OBJECT

private slots:
    void spawnFitsEmptyBoard();
    void wallBoundsAndCollision();
    void lockAndClearMultipleRows();
    void ghostProjectionStopsAboveStack();
    void srsWallKickNearRightWall();
};

void TestCore::spawnFitsEmptyBoard()
{
    Board board;
    for (int i = 1; i <= kPieceTypeCount; ++i) {
        const auto type = static_cast<PieceType>(i);
        const PieceState spawned = spawnPiece(type);
        QVERIFY2(board.canPlace(spawned), "Every tetromino must fit on an empty board");
    }
}

void TestCore::wallBoundsAndCollision()
{
    Board board;
    PieceState tPiece = spawnPiece(PieceType::T);

    tPiece.x = -1;
    QVERIFY(!board.canPlace(tPiece));

    tPiece.x = Board::kColumns - 2;
    QVERIFY(!board.canPlace(tPiece));

    tPiece.x = 3;
    tPiece.y = Board::kRows - 1;
    QVERIFY(!board.canPlace(tPiece));

    board.setCell(4, 5, PieceType::J);
    tPiece.x = 3;
    tPiece.y = 5;
    QVERIFY(!board.canPlace(tPiece));
}

void TestCore::lockAndClearMultipleRows()
{
    Board board;
    // Fill bottom two rows completely, plus a marker cell above them.
    for (int col = 0; col < Board::kColumns; ++col) {
        board.setCell(col, 18, PieceType::L);
        board.setCell(col, 19, PieceType::I);
    }
    board.setCell(2, 17, PieceType::T);

    const std::vector<int> full = board.fullRows();
    QCOMPARE(full.size(), static_cast<std::size_t>(2));
    QCOMPARE(full[0], 18);
    QCOMPARE(full[1], 19);

    const int cleared = board.clearRows(full);
    QCOMPARE(cleared, 2);
    QCOMPARE(board.cellAt(2, 19), PieceType::T);
    QCOMPARE(board.cellAt(2, 17), PieceType::None);
    QVERIFY(board.fullRows().empty());
}

void TestCore::ghostProjectionStopsAboveStack()
{
    Board board;
    const PieceState oPiece = spawnPiece(PieceType::O);
    // O occupies local rows 0..1, so lowest valid y on empty 20-row board is 18.
    QCOMPARE(board.ghostY(oPiece), 18);

    board.setCell(4, 15, PieceType::Z);
    QCOMPARE(board.ghostY(oPiece), 13);
}

void TestCore::srsWallKickNearRightWall()
{
    Board board;
    // Vertical I-piece (rotation 1 occupies local col 2) flush against the right wall.
    PieceState iPiece{PieceType::I, 1, Board::kColumns - 3, 5};
    QVERIFY(board.canPlace(iPiece));

    // Rotating to horizontal (rotation 2) without a kick overflows the right wall.
    PieceState rotated = iPiece;
    rotated.rotation = 2;
    QVERIFY(!board.canPlace(rotated));

    // Applying the SRS kick table finds a valid shifted placement.
    bool kicked = false;
    for (const CellOffset &offset : wallKicks(PieceType::I, 1, 2)) {
        PieceState candidate = rotated;
        candidate.x += offset.x;
        candidate.y += offset.y;
        if (board.canPlace(candidate)) {
            kicked = true;
            break;
        }
    }
    QVERIFY(kicked);
}

QTEST_MAIN(TestCore)
#include "TestCore.moc"
