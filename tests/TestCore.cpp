#include "Board.h"
#include "Tetromino.h"

#include <QtTest/QtTest>

using namespace KubeDrop;

class TestCore : public QObject
{
    Q_OBJECT

private slots:
    void normalizeRotationHandlesNegativeAndWrap();
    void allShapesHaveFourUniqueCellsAndFitAtSpawn();
    void srsWallKicksAreSymmetric();
    void wallBoundsAndCollision();
    void lockPieceWritesCellsAndDetectsTopOut();
    void clearNonContiguousTopAndInvalidRows();
    void gravityCascadeCompactsFloatingBlocks();
    void ghostProjectionStopsAboveStack();
    void srsWallKicksForIAndJLSTZ();
};

void TestCore::normalizeRotationHandlesNegativeAndWrap()
{
    QCOMPARE(normalizeRotation(0), 0);
    QCOMPARE(normalizeRotation(4), 0);
    QCOMPARE(normalizeRotation(-1), 3);
    QCOMPARE(normalizeRotation(-5), 3);
    QCOMPARE(normalizeRotation(7), 3);
}

void TestCore::allShapesHaveFourUniqueCellsAndFitAtSpawn()
{
    Board board;
    for (int i = 1; i <= PieceTypeCount; ++i) {
        const auto type = static_cast<PieceType>(i);
        QVERIFY(board.canPlace(spawnPiece(type)));

        for (int rot = 0; rot < RotationCount; ++rot) {
            const ShapeCells cells = pieceShape(type, rot);
            for (std::size_t a = 0; a < cells.size(); ++a) {
                for (std::size_t b = a + 1; b < cells.size(); ++b) {
                    const bool same = (cells[a].x == cells[b].x && cells[a].y == cells[b].y);
                    QVERIFY2(!same, "Piece shape must have 4 distinct cells");
                }
            }
        }
    }
}

void TestCore::srsWallKicksAreSymmetric()
{
    const std::array<std::pair<int, int>, 4> pairs = {{{0, 1}, {1, 2}, {2, 3}, {3, 0}}};
    const std::array<PieceType, 2> representativeTypes = {PieceType::I, PieceType::T};

    for (PieceType type : representativeTypes) {
        for (const auto &[from, to] : pairs) {
            const KickOffsets forward = wallKicks(type, from, to);
            const KickOffsets reverse = wallKicks(type, to, from);
            for (std::size_t i = 0; i < forward.size(); ++i) {
                QCOMPARE(forward[i].x, -reverse[i].x);
                QCOMPARE(forward[i].y, -reverse[i].y);
            }
        }
    }
}

void TestCore::wallBoundsAndCollision()
{
    Board board;
    PieceState tPiece = spawnPiece(PieceType::T);

    QVERIFY(!board.canPlace(PieceState{PieceType::None, 0, 3, 3}));

    tPiece.x = -1;
    QVERIFY(!board.canPlace(tPiece));

    tPiece.x = Board::Columns - 2;
    QVERIFY(!board.canPlace(tPiece));

    tPiece.x = 3;
    tPiece.y = Board::Rows - 1;
    QVERIFY(!board.canPlace(tPiece));

    board.setCell(4, 5, PieceType::J);
    tPiece.x = 3;
    tPiece.y = 5;
    QVERIFY(!board.canPlace(tPiece));
}

void TestCore::lockPieceWritesCellsAndDetectsTopOut()
{
    Board board;

    // Empty piece must be rejected without mutating board.
    board.setCell(3, 3, PieceType::L);
    QVERIFY(!board.lockPiece(PieceState{PieceType::None, 0, 3, 3}));
    QCOMPARE(board.cellAt(3, 3), PieceType::L);

    // Normal in-bounds lock.
    const PieceState oPiece{PieceType::O, 0, 3, 18};
    QVERIFY(board.lockPiece(oPiece));
    QCOMPARE(board.cellAt(4, 18), PieceType::O);
    QCOMPARE(board.cellAt(5, 19), PieceType::O);

    // Locking with any cell above y = 0 signals top-out.
    const PieceState aboveSkyline{PieceType::T, 0, 3, -1};
    QVERIFY(!board.lockPiece(aboveSkyline));
    // Cells that are inside (y == 0) are still written.
    QCOMPARE(board.cellAt(4, 0), PieceType::T);
}

void TestCore::clearNonContiguousTopAndInvalidRows()
{
    Board board;
    for (int col = 0; col < Board::Columns; ++col) {
        board.setCell(col, 0, PieceType::S);
        board.setCell(col, 16, PieceType::L);
        board.setCell(col, 19, PieceType::I);
    }
    board.setCell(2, 15, PieceType::T);
    board.setCell(5, 17, PieceType::J);
    board.setCell(7, 18, PieceType::Z);

    const std::vector<int> full = board.fullRows();
    QCOMPARE(full, (std::vector<int>{0, 16, 19}));

    // Duplicate and out-of-bounds indices must be ignored safely.
    const int cleared = board.clearRows({-1, 0, 16, 16, 19, 99});
    QCOMPARE(cleared, 3);
    QCOMPARE(board.cellAt(7, 19), PieceType::Z);
    QCOMPARE(board.cellAt(5, 18), PieceType::J);
    QCOMPARE(board.cellAt(2, 17), PieceType::T);
    QCOMPARE(board.cellAt(2, 15), PieceType::None);
    QCOMPARE(board.cellAt(0, 0), PieceType::None);
    QVERIFY(board.fullRows().empty());
}

void TestCore::gravityCascadeCompactsFloatingBlocks()
{
    Board board;
    QVERIFY(!board.canCascade());
    QCOMPARE(board.applyGravityCascade(), 0);

    // Already grounded blocks on the bottom row cannot cascade.
    board.setCell(0, 19, PieceType::I);
    board.setCell(1, 19, PieceType::O);
    QVERIFY(!board.canCascade());

    // Place floating blocks above gaps in two columns.
    board.setCell(0, 17, PieceType::T); // gap at row 18
    board.setCell(0, 15, PieceType::L); // gap at row 16
    board.setCell(4, 10, PieceType::S); // empty below all the way to row 19
    QVERIFY(board.canCascade());

    const int moved = board.applyGravityCascade();
    QCOMPARE(moved, 3);
    QCOMPARE(board.cellAt(0, 19), PieceType::I);
    QCOMPARE(board.cellAt(0, 18), PieceType::T);
    QCOMPARE(board.cellAt(0, 17), PieceType::L);
    QCOMPARE(board.cellAt(0, 15), PieceType::None);
    QCOMPARE(board.cellAt(4, 19), PieceType::S);
    QCOMPARE(board.cellAt(4, 10), PieceType::None);
    QVERIFY(!board.canCascade());
}

void TestCore::ghostProjectionStopsAboveStack()
{
    Board board;
    const PieceState oPiece = spawnPiece(PieceType::O);
    QCOMPARE(board.ghostY(oPiece), 18);

    board.setCell(4, 15, PieceType::Z);
    QCOMPARE(board.ghostY(oPiece), 13);
}

void TestCore::srsWallKicksForIAndJLSTZ()
{
    Board board;

    // 1. I-piece right wall kick (1 -> 2).
    PieceState iPiece{PieceType::I, 1, Board::Columns - 3, 5};
    QVERIFY(board.canPlace(iPiece));
    PieceState iRotated = iPiece;
    iRotated.rotation = 2;
    QVERIFY(!board.canPlace(iRotated));

    bool iKicked = false;
    for (const CellOffset &offset : wallKicks(PieceType::I, 1, 2)) {
        PieceState candidate = iRotated;
        candidate.x += offset.x;
        candidate.y += offset.y;
        if (board.canPlace(candidate)) {
            iKicked = true;
            break;
        }
    }
    QVERIFY(iKicked);

    // 2. T-piece left wall kick (1 -> 2).
    PieceState tLeft{PieceType::T, 1, -1, 10};
    QVERIFY(board.canPlace(tLeft));
    PieceState tLeftRot = tLeft;
    tLeftRot.rotation = 2;
    QVERIFY(!board.canPlace(tLeftRot));

    bool tKicked = false;
    for (const CellOffset &offset : wallKicks(PieceType::T, 1, 2)) {
        PieceState candidate = tLeftRot;
        candidate.x += offset.x;
        candidate.y += offset.y;
        if (board.canPlace(candidate)) {
            tKicked = true;
            break;
        }
    }
    QVERIFY(tKicked);
}

QTEST_GUILESS_MAIN(TestCore)
#include "TestCore.moc"
