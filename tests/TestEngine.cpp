#include "engine/Engine.h"

#include <QSet>
#include <QSignalSpy>
#include <QtTest/QtTest>

using namespace KubeDrop;

class TestEngine : public QObject {
    Q_OBJECT

private slots:
    void sevenBagContainsAllSevenPieces();
    void holdSwapsOncePerTurn();
    void hardDropIncreasesScoreAndLocks();
    void pauseAndResumeToggleState();
    void boardModelReflectsActiveAndGhostCells();
    void topOutTransitionsToOver();
};

void TestEngine::sevenBagContainsAllSevenPieces()
{
    Engine engine;
    engine.setSeed(42);
    engine.start(Engine::Mode::Endless);

    QSet<int> seen;
    for (int i = 0; i < kPieceTypeCount; ++i) {
        seen.insert(static_cast<int>(engine.activePiece().type));
        engine.hardDrop();
        engine.completePendingLineClear();
    }

    QCOMPARE(seen.size(), kPieceTypeCount);
    QVERIFY(!seen.contains(static_cast<int>(PieceType::None)));
}

void TestEngine::holdSwapsOncePerTurn()
{
    Engine engine;
    engine.setSeed(7);
    engine.start(Engine::Mode::Endless);

    const int firstType = static_cast<int>(engine.activePiece().type);
    const int queuedNext = engine.nextPiece();

    QVERIFY(engine.canHold());
    QVERIFY(engine.hold());
    QCOMPARE(engine.holdPiece(), firstType);
    QCOMPARE(static_cast<int>(engine.activePiece().type), queuedNext);
    QVERIFY(!engine.canHold());

    // Second hold before locking must be rejected.
    QVERIFY(!engine.hold());

    // Locking the piece re-enables hold.
    engine.hardDrop();
    engine.completePendingLineClear();
    QVERIFY(engine.canHold());
}

void TestEngine::hardDropIncreasesScoreAndLocks()
{
    Engine engine;
    engine.setSeed(123);
    engine.start(Engine::Mode::Endless);

    QSignalSpy lockSpy(&engine, &Engine::pieceLocked);
    const int initialScore = engine.score();

    engine.hardDrop();

    QCOMPARE(lockSpy.count(), 1);
    QVERIFY(engine.score() > initialScore);
}

void TestEngine::pauseAndResumeToggleState()
{
    Engine engine;
    engine.setSeed(99);
    engine.start(Engine::Mode::Endless);
    QCOMPARE(engine.state(), Engine::State::Playing);

    engine.togglePause();
    QCOMPARE(engine.state(), Engine::State::Paused);
    QVERIFY(!engine.moveLeft());

    engine.togglePause();
    QCOMPARE(engine.state(), Engine::State::Playing);
}

void TestEngine::boardModelReflectsActiveAndGhostCells()
{
    Engine engine;
    engine.setSeed(55);
    engine.start(Engine::Mode::Endless);

    BoardModel *model = engine.boardModel();
    QCOMPARE(model->rowCount(), Board::kCellCount);

    int activeCells = 0;
    int ghostCells = 0;
    for (int i = 0; i < model->rowCount(); ++i) {
        const QModelIndex idx = model->index(i);
        const int type = model->data(idx, BoardModel::PieceTypeRole).toInt();
        const bool isGhost = model->data(idx, BoardModel::IsGhostRole).toBool();
        if (type != 0) {
            if (isGhost) {
                ++ghostCells;
            } else {
                ++activeCells;
            }
        }
    }

    QCOMPARE(activeCells, 4);
    QCOMPARE(ghostCells, 4);
}

void TestEngine::topOutTransitionsToOver()
{
    Engine engine;
    engine.setSeed(2026);
    engine.start(Engine::Mode::Endless);

    QSignalSpy endedSpy(&engine, &Engine::ended);
    for (int i = 0; i < 40 && engine.state() != Engine::State::Over; ++i) {
        engine.hardDrop();
        engine.completePendingLineClear();
    }

    QCOMPARE(engine.state(), Engine::State::Over);
    QCOMPARE(endedSpy.count(), 1);
}

QTEST_MAIN(TestEngine)
#include "TestEngine.moc"
