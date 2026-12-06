#include "Engine.h"

#include <QAbstractItemModelTester>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSet>
#include <QSignalSpy>
#include <QtTest/QtTest>

using namespace KubeDrop;

class TestEngine : public QObject
{
    Q_OBJECT

private slots:
    void qmlModuleInstantiatesEngine();
    void boardModelPassesQtModelTester();
    void sevenBagContainsAllSevenPiecesAcrossMultipleBags();
    void movementSoftDropAndRotation();
    void holdFirstAndSubsequentSwaps();
    void lineClearScoringComboAndLevelUp();
    void sprint40RemainingLinesAndVictoryWithoutSpuriousLevelUp();
    void pauseDuringLineClearingTransitionsOnce();
    void lockDelayResetCapPreventsInfiniteStall();
    void gravityPulseCollapsesGapsTriggersCascadeAndPreservesActivePiece();
    void gravityPulseLiftsOverlappedActivePieceAboveCollapsedOverhang();
    void gravityPulseFiveLineCascadeScoresAboveQuad();
    void gravityPulseOrganicChargingAndSprintVictory();
    void gravityPulsePauseDuringCascadeAndNonCascadeSupportDrop();
    void stopResetsSessionStateCleanly();
    void topOutTransitionsToOver();
};

void TestEngine::qmlModuleInstantiatesEngine()
{
    QQmlEngine qmlEngine;
    QQmlComponent component(&qmlEngine);
    component.setData("import KubeDrop\nEngine {}\n", QUrl());
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    std::unique_ptr<QObject> instance(component.create());
    QVERIFY(instance != nullptr);
    auto *engine = qobject_cast<Engine *>(instance.get());
    QVERIFY(engine != nullptr);
    QCOMPARE(engine->columns(), Board::Columns);
    QCOMPARE(engine->rows(), Board::Rows);
}

void TestEngine::boardModelPassesQtModelTester()
{
    Engine engine;
    engine.setSeed(55);
    QAbstractItemModelTester tester(engine.boardModel(),
                                    QAbstractItemModelTester::FailureReportingMode::QtTest);

    QSignalSpy dataChangedSpy(engine.boardModel(), &QAbstractItemModel::dataChanged);
    engine.start(Engine::Mode::Endless);
    QVERIFY(dataChangedSpy.count() > 0);

    // Every dataChanged emitted by sync() must carry explicit non-empty role filters.
    for (const QList<QVariant> &args : dataChangedSpy) {
        const auto roles = args.at(2).value<QList<int>>();
        QVERIFY(!roles.isEmpty());
    }

    int activeCells = 0;
    int ghostCells = 0;
    BoardModel *model = engine.boardModel();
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

void TestEngine::sevenBagContainsAllSevenPiecesAcrossMultipleBags()
{
    Engine engine;
    engine.setSeed(42);
    engine.start(Engine::Mode::Endless);

    for (int bagIdx = 0; bagIdx < 2; ++bagIdx) {
        QSet<int> seen;
        for (int i = 0; i < PieceTypeCount; ++i) {
            seen.insert(static_cast<int>(engine.activePiece().type));
            engine.m_board.clear();
            engine.hardDrop();
            engine.finishLineClear();
        }
        QCOMPARE(seen.size(), PieceTypeCount);
        QVERIFY(!seen.contains(static_cast<int>(PieceType::None)));
    }
}

void TestEngine::movementSoftDropAndRotation()
{
    Engine engine;
    engine.setSeed(101);
    engine.start(Engine::Mode::Endless);

    // Force a T-piece at center so rotation is deterministic.
    engine.m_activePiece = PieceState{PieceType::T, 0, 3, 2};
    engine.syncModel();

    QVERIFY(engine.moveLeft());
    QCOMPARE(engine.activePiece().x, 2);

    QVERIFY(engine.moveRight());
    QCOMPARE(engine.activePiece().x, 3);

    const int scoreBefore = engine.score();
    QVERIFY(engine.softDrop());
    QCOMPARE(engine.activePiece().y, 3);
    QCOMPARE(engine.score(), scoreBefore + 1);

    QVERIFY(engine.rotateClockwise());
    QCOMPARE(engine.activePiece().rotation, 1);

    QVERIFY(engine.rotateCounterClockwise());
    QCOMPARE(engine.activePiece().rotation, 0);

    // O-piece rotation must short-circuit with no phantom rotated signal.
    engine.m_activePiece = PieceState{PieceType::O, 0, 3, 2};
    QSignalSpy rotateSpy(&engine, &Engine::pieceRotated);
    QVERIFY(!engine.rotateClockwise());
    QCOMPARE(rotateSpy.count(), 0);
}

void TestEngine::holdFirstAndSubsequentSwaps()
{
    Engine engine;
    engine.setSeed(7);
    engine.start(Engine::Mode::Endless);

    QSignalSpy movedSpy(&engine, &Engine::pieceMoved);
    const int firstType = static_cast<int>(engine.activePiece().type);
    const int queuedNext = engine.nextPiece();

    QVERIFY(engine.canHold());
    QVERIFY(engine.hold());
    QCOMPARE(engine.holdPiece(), firstType);
    QCOMPARE(static_cast<int>(engine.activePiece().type), queuedNext);
    QCOMPARE(movedSpy.count(), 1);
    QVERIFY(!engine.canHold());
    QVERIFY(!engine.hold());

    // Lock piece to re-enable hold, then verify second-turn swap returns firstType.
    engine.hardDrop();
    engine.finishLineClear();
    QVERIFY(engine.canHold());

    const int thirdType = static_cast<int>(engine.activePiece().type);
    QVERIFY(engine.hold());
    QCOMPARE(engine.holdPiece(), thirdType);
    QCOMPARE(static_cast<int>(engine.activePiece().type), firstType);
    QCOMPARE(movedSpy.count(), 2);
}

void TestEngine::lineClearScoringComboAndLevelUp()
{
    Engine engine;
    engine.setSeed(12);
    engine.start(Engine::Mode::Endless);

    QSignalSpy clearedSpy(&engine, &Engine::linesCleared);
    QSignalSpy levelUpSpy(&engine, &Engine::levelUp);

    // Build a 9-column bottom row and drop an I-piece vertically into column 9.
    for (int col = 0; col < Board::Columns - 1; ++col) {
        engine.m_board.setCell(col, 19, PieceType::L);
    }
    engine.m_activePiece = PieceState{PieceType::I, 1, 7, 16}; // occupies col 9, rows 16..19
    engine.hardDrop();

    QCOMPARE(engine.state(), Engine::State::LineClearing);
    QCOMPARE(clearedSpy.count(), 1);
    QCOMPARE(clearedSpy.at(0).at(0).toInt(), 1);
    QCOMPARE(clearedSpy.at(0).at(1).toInt(), 0); // first clear = combo 0

    // Verify BoardModel marks row 19 with isClearing = true.
    const QModelIndex bottomCell = engine.boardModel()->index(19 * Board::Columns);
    QCOMPARE(engine.boardModel()->data(bottomCell, BoardModel::IsClearingRole).toBool(), true);

    engine.finishLineClear();
    QCOMPARE(engine.state(), Engine::State::Playing);
    QCOMPARE(engine.lines(), 1);
    QCOMPARE(engine.score(), 100);

    // Consecutive clear triggers combo = 1 (+50 bonus) and levelUp at 10 lines.
    engine.m_lines = 9;
    engine.m_board.clear();
    for (int col = 0; col < Board::Columns - 1; ++col) {
        engine.m_board.setCell(col, 19, PieceType::J);
    }
    engine.m_activePiece = PieceState{PieceType::I, 1, 7, 16};
    engine.hardDrop();

    QCOMPARE(clearedSpy.count(), 2);
    QCOMPARE(clearedSpy.at(1).at(1).toInt(), 1); // combo incremented

    engine.finishLineClear();
    QCOMPARE(engine.lines(), 10);
    QCOMPARE(engine.level(), 2);
    QCOMPARE(levelUpSpy.count(), 1);
    QCOMPARE(engine.score(), 100 + 100 + 50);
}

void TestEngine::sprint40RemainingLinesAndVictoryWithoutSpuriousLevelUp()
{
    Engine engine;
    engine.setSeed(33);

    QSignalSpy remainingSpy(&engine, &Engine::remainingLinesChanged);
    engine.start(Engine::Mode::Sprint40);
    QCOMPARE(engine.remainingLines(), Engine::SprintTargetLines);
    QCOMPARE(remainingSpy.count(), 1);

    QSignalSpy wonSpy(&engine, &Engine::won);
    QSignalSpy levelUpSpy(&engine, &Engine::levelUp);

    // Position at 39 lines (level 4) and clear the 40th line.
    engine.m_lines = 39;
    engine.m_level = 4;
    for (int col = 0; col < Board::Columns - 1; ++col) {
        engine.m_board.setCell(col, 19, PieceType::S);
    }
    engine.m_activePiece = PieceState{PieceType::I, 1, 7, 16};
    engine.hardDrop();
    engine.finishLineClear();

    QCOMPARE(engine.state(), Engine::State::Victory);
    QCOMPARE(engine.remainingLines(), 0);
    QCOMPARE(wonSpy.count(), 1);
    QCOMPARE(levelUpSpy.count(), 0);
}

void TestEngine::pauseDuringLineClearingTransitionsOnce()
{
    Engine engine;
    engine.setSeed(88);
    engine.start(Engine::Mode::Endless);

    for (int col = 0; col < Board::Columns - 1; ++col) {
        engine.m_board.setCell(col, 19, PieceType::T);
    }
    engine.m_activePiece = PieceState{PieceType::I, 1, 7, 16};
    engine.hardDrop();
    QCOMPARE(engine.state(), Engine::State::LineClearing);

    QSignalSpy stateSpy(&engine, &Engine::stateChanged);
    engine.togglePause();

    QCOMPARE(engine.state(), Engine::State::Paused);
    QCOMPARE(stateSpy.count(), 1);
    QVERIFY(!engine.moveLeft());

    engine.togglePause();
    QCOMPARE(engine.state(), Engine::State::Playing);
}

void TestEngine::lockDelayResetCapPreventsInfiniteStall()
{
    Engine engine;
    engine.setSeed(19);
    engine.start(Engine::Mode::Endless);

    // Place a grounded T-piece on the floor and slide back/forth until cap locks it.
    engine.m_activePiece = PieceState{PieceType::T, 0, 3, 18};
    engine.m_lowestPieceY = 18;
    engine.syncModel();

    QSignalSpy lockSpy(&engine, &Engine::pieceLocked);
    for (int i = 0; i < Engine::MaxLockResets + 2 && lockSpy.count() == 0; ++i) {
        if ((i % 2) == 0) {
            engine.moveRight();
        } else {
            engine.moveLeft();
        }
    }

    QCOMPARE(lockSpy.count(), 1);
}

void TestEngine::gravityPulseCollapsesGapsTriggersCascadeAndPreservesActivePiece()
{
    Engine engine;
    engine.setSeed(303);
    engine.start(Engine::Mode::Endless);

    QCOMPARE(engine.pulseCharge(), 0);
    QVERIFY(!engine.pulseReady());
    QVERIFY(!engine.triggerPulse());

    // Charge to full; firing on a flat board must refuse without wasting charge.
    engine.setPulseCharge(Engine::PulseChargeTarget);
    QVERIFY(engine.pulseReady());
    QVERIFY(!engine.pulseAvailable());
    QVERIFY(!engine.triggerPulse());
    QCOMPARE(engine.pulseCharge(), Engine::PulseChargeTarget);

    // Build a row with one gap at (col 9, row 19) and a floating block directly above it.
    for (int col = 0; col < Board::Columns - 1; ++col) {
        engine.m_board.setCell(col, 19, PieceType::J);
    }
    engine.m_board.setCell(9, 17, PieceType::L);
    engine.updatePulseAvailability();
    QVERIFY(engine.pulseAvailable());

    const PieceState activeBefore = engine.activePiece();
    QSignalSpy pulseSpy(&engine, &Engine::pulseTriggered);
    QSignalSpy clearSpy(&engine, &Engine::linesCleared);

    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.pulseCharge(), 0);
    QCOMPARE(engine.state(), Engine::State::LineClearing);
    QCOMPARE(pulseSpy.count(), 1);
    QCOMPARE(pulseSpy.at(0).at(0).toInt(), 1); // 1 block settled
    QCOMPARE(pulseSpy.at(0).at(1).toInt(), 1); // 1 cascade row formed
    QCOMPARE(clearSpy.count(), 1);

    // Completing the cascade awards base + pulse bonus, keeps active piece, and does not
    // self-charge.
    const int scoreBefore = engine.score();
    engine.finishLineClear();
    QCOMPARE(engine.state(), Engine::State::Playing);
    QCOMPARE(engine.lines(), 1);
    QCOMPARE(engine.score(), scoreBefore + 100 + 150);
    QCOMPARE(engine.pulseCharge(), 0);
    QCOMPARE(engine.activePiece().type, activeBefore.type);
    QCOMPARE(engine.activePiece().x, activeBefore.x);
    QCOMPARE(engine.activePiece().y, activeBefore.y);
}

void TestEngine::gravityPulseLiftsOverlappedActivePieceAboveCollapsedOverhang()
{
    Engine engine;
    engine.setSeed(404);
    engine.start(Engine::Mode::Endless);

    // Place an overhanging locked block directly above where the active O-piece is tucked.
    engine.m_board.setCell(4, 15, PieceType::I);
    engine.m_board.setCell(5, 15, PieceType::I);
    engine.m_activePiece = PieceState{PieceType::O, 0, 3, 18}; // occupies cols 4..5, rows 18..19
    engine.setPulseCharge(Engine::PulseChargeTarget);
    QVERIFY(engine.pulseAvailable());

    QVERIFY(engine.triggerPulse());
    // Locked blocks fell to row 19; active O-piece must be lifted cleanly out of overlap.
    QVERIFY(engine.board().canPlace(engine.activePiece()));
    QCOMPARE(engine.board().cellAt(4, 19), PieceType::I);
    QCOMPARE(engine.board().cellAt(5, 19), PieceType::I);
    QCOMPARE(engine.activePiece().y, 17);
}

void TestEngine::gravityPulseFiveLineCascadeScoresAboveQuad()
{
    Engine engine;
    engine.setSeed(505);
    engine.start(Engine::Mode::Endless);

    // Fill 5 rows in cols 0..8 and stack 5 floating blocks above a bottom gap in col 9.
    for (int row = 15; row < Board::Rows; ++row) {
        for (int col = 0; col < Board::Columns - 1; ++col) {
            engine.m_board.setCell(col, row, PieceType::J);
        }
    }
    for (int row = 10; row < 15; ++row) {
        engine.m_board.setCell(9, row, PieceType::L);
    }
    engine.setPulseCharge(Engine::PulseChargeTarget);

    const int scoreBefore = engine.score();
    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.state(), Engine::State::LineClearing);
    engine.finishLineClear();

    QCOMPARE(engine.lines(), 5);
    // Base (800 + 300 = 1100) + Pulse bonus (5 * 150 = 750) at level 1.
    QCOMPARE(engine.score(), scoreBefore + 1100 + 750);
}

void TestEngine::gravityPulseOrganicChargingAndSprintVictory()
{
    Engine engine;
    engine.setSeed(606);
    engine.start(Engine::Mode::Sprint40);

    // Organic charging via 4 regular clears caps cleanly at PulseChargeTarget.
    for (int clearIdx = 0; clearIdx < Engine::PulseChargeTarget; ++clearIdx) {
        engine.m_board.clear();
        for (int col = 0; col < Board::Columns - 1; ++col) {
            engine.m_board.setCell(col, 19, PieceType::S);
        }
        engine.m_activePiece = PieceState{PieceType::I, 1, 7, 16};
        engine.hardDrop();
        engine.finishLineClear();
        QCOMPARE(engine.pulseCharge(), clearIdx + 1);
    }
    QVERIFY(engine.pulseReady());

    // Position at 39 lines and win Sprint40 via a Gravity Pulse cascade.
    engine.m_lines = Engine::SprintTargetLines - 1;
    engine.m_level = 4;
    engine.m_board.clear();
    for (int col = 0; col < Board::Columns - 1; ++col) {
        engine.m_board.setCell(col, 19, PieceType::T);
    }
    engine.m_board.setCell(9, 17, PieceType::O);
    engine.updatePulseAvailability();

    QSignalSpy wonSpy(&engine, &Engine::won);
    QSignalSpy levelUpSpy(&engine, &Engine::levelUp);
    QVERIFY(engine.triggerPulse());
    engine.finishLineClear();

    QCOMPARE(engine.state(), Engine::State::Victory);
    QCOMPARE(wonSpy.count(), 1);
    QCOMPARE(levelUpSpy.count(), 0);
}

void TestEngine::gravityPulsePauseDuringCascadeAndNonCascadeSupportDrop()
{
    Engine engine;
    engine.setSeed(707);
    engine.start(Engine::Mode::Endless);

    // 1. Non-cascade pulse removes support under a grounded piece, stopping its lock timer.
    engine.m_board.setCell(4, 17, PieceType::Z);
    engine.m_board.setCell(5, 17, PieceType::Z);
    engine.m_activePiece = PieceState{PieceType::O, 0, 3, 15};
    engine.refreshLockTimer(false);
    QVERIFY(engine.m_lockTimer.isActive());

    engine.setPulseCharge(Engine::PulseChargeTarget);
    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.state(), Engine::State::Playing);
    QVERIFY(!engine.m_lockTimer.isActive());

    // 2. Pausing during a Pulse cascade transitions once to Paused and preserves active piece.
    engine.m_board.clear();
    for (int col = 0; col < Board::Columns - 1; ++col) {
        engine.m_board.setCell(col, 19, PieceType::J);
    }
    engine.m_board.setCell(9, 17, PieceType::I);
    engine.m_activePiece = PieceState{PieceType::T, 0, 3, 2};
    engine.setPulseCharge(Engine::PulseChargeTarget);

    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.state(), Engine::State::LineClearing);

    QSignalSpy stateSpy(&engine, &Engine::stateChanged);
    engine.togglePause();
    QCOMPARE(engine.state(), Engine::State::Paused);
    QCOMPARE(stateSpy.count(), 1);
    QVERIFY(!engine.pulseAvailable());
    QCOMPARE(engine.activePiece().type, PieceType::T);
}

void TestEngine::stopResetsSessionStateCleanly()
{
    Engine engine;
    engine.setSeed(77);
    engine.start(Engine::Mode::Endless);
    engine.hardDrop();
    engine.finishLineClear();
    QVERIFY(engine.score() > 0);

    engine.stop();
    QCOMPARE(engine.state(), Engine::State::Idle);
    QCOMPARE(engine.score(), 0);
    QCOMPARE(engine.level(), 1);
    QCOMPARE(engine.lines(), 0);
    QCOMPARE(engine.combo(), 0);
    QCOMPARE(engine.holdPiece(), 0);
    QCOMPARE(engine.nextPiece(), 0);
    QCOMPARE(engine.elapsedMs(), 0);
}

void TestEngine::topOutTransitionsToOver()
{
    Engine engine;
    engine.setSeed(2026);
    engine.start(Engine::Mode::Endless);

    QSignalSpy endedSpy(&engine, &Engine::ended);
    for (int i = 0; i < 40 && engine.state() != Engine::State::Over; ++i) {
        engine.hardDrop();
        engine.finishLineClear();
    }

    QCOMPARE(engine.state(), Engine::State::Over);
    QCOMPARE(endedSpy.count(), 1);
}

QTEST_GUILESS_MAIN(TestEngine)
#include "TestEngine.moc"
