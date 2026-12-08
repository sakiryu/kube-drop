#include "Engine.h"
#include "TestHelpers.h"

#include <QAbstractItemModelTester>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QtTest/QtTest>

#include <memory>
#include <set>

using namespace KubeDrop;
using namespace KubeDrop::TestHelpers;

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
    void sprint40VictoryTimingWithoutSpuriousLevelUp();
    void pausePreservesRemainingTimersAndFreezesStopwatch();
    void pauseDuringLineClearingTransitionsOnce();
    void lockDelayResetCapPreventsInfiniteStall();
    void gravityPulseCollapsesGapsTriggersCascadeAndPreservesActivePiece();
    void gravityPulseLiftsOverlappedActivePieceAboveCollapsedOverhang();
    void gravityPulseSkylineOverlapLiftsToExactMaxLimit();
    void gravityPulseFiveLineCascadeScoresAboveQuad();
    void gravityPulseNonCascadeSupportDropStopsLockTimer();
    void gravityPulsePauseDuringCascadePreservesActivePiece();
    void stopResetsSessionState();
    void startEmitsNextPieceChangedEvenForConstantPiece();
    void clockTimerOnlyTicksInSprintMode();
    void topOutTransitionsToOver();
    void invalidConfigIsClampedSafely();

private:
    static Engine::Config fastConfig(Engine::Config config = {});
    static void clearDoubleWithO(Engine &engine, bool waitUntilPlaying = true);
    static void setupPulseCascadeBoard(Engine &engine, std::size_t shelfLayers,
                                       std::size_t extraOverhangOs,
                                       bool verifyPrePulseGuard = false);
};

Engine::Config TestEngine::fastConfig(Engine::Config config)
{
    config.lineClearDelayMs = 10;
    return config;
}

void TestEngine::clearDoubleWithO(Engine &engine, bool waitUntilPlaying)
{
    dropDoubleWithO(engine);
    if (waitUntilPlaying) {
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);
    }
}

void TestEngine::setupPulseCascadeBoard(Engine &engine, std::size_t shelfLayers,
                                        std::size_t extraOverhangOs, bool verifyPrePulseGuard)
{
    engine.setPieceGenerator(
        pieceQueueGenerator(makePulseCascadeSequence(shelfLayers, extraOverhangOs)));
    engine.start(Engine::Mode::Endless);

    if (verifyPrePulseGuard) {
        QCOMPARE(engine.pulseCharge(), 0);
        QVERIFY(!engine.pulseReady());
        QVERIFY(!engine.triggerPulse());
    }

    clearDoubleWithO(engine, true);

    if (verifyPrePulseGuard) {
        // Pulse is full, but the board is flat so triggerPulse must return false.
        QVERIFY(engine.pulseReady());
        QVERIFY(!engine.pulseAvailable());
        QVERIFY(!engine.triggerPulse());
        QCOMPARE(engine.pulseCharge(), 2);
    }

    dropPulseShelfAndOverhang(engine, shelfLayers, extraOverhangOs);
}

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
    QCOMPARE(engine->sprintTargetLines(), Engine::SprintTargetLines);
}

void TestEngine::boardModelPassesQtModelTester()
{
    Engine engine;
    engine.setSeed(55);
    // Hooks BoardModel signals via RAII and fails the test on any QAbstractItemModel violation.
    QAbstractItemModelTester tester(engine.boardModel(),
                                    QAbstractItemModelTester::FailureReportingMode::QtTest);

    QSignalSpy dataChangedSpy(engine.boardModel(), &QAbstractItemModel::dataChanged);
    engine.start(Engine::Mode::Endless);
    QVERIFY(dataChangedSpy.count() > 0);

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
    Engine engine(fastConfig());
    engine.setSeed(42);
    engine.start(Engine::Mode::Endless);

    for (int bagIdx = 0; bagIdx < 2; ++bagIdx) {
        std::set<PieceType> seen;
        for (int i = 0; i < PieceTypeCount; ++i) {
            seen.insert(engine.activePiece().type);
            // Spread drops across columns 0, 3, and 6 so 14 pieces never top out.
            dropAtColumn(engine, (i % 3) * 3);
            if (engine.state() == Engine::State::LineClearing) {
                QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);
            }
        }
        QCOMPARE(seen.size(), AllPieceTypes.size());
        QVERIFY(!seen.contains(PieceType::None));
    }
}

void TestEngine::movementSoftDropAndRotation()
{
    Engine engine(fastConfig());
    engine.setPieceGenerator(scriptedPieces({PieceType::T, PieceType::O}));
    engine.start(Engine::Mode::Endless);

    QCOMPARE(engine.activePiece().type, PieceType::T);
    const int startX = engine.activePiece().x;
    const int startY = engine.activePiece().y;

    QVERIFY(engine.moveLeft());
    QCOMPARE(engine.activePiece().x, startX - 1);

    QVERIFY(engine.moveRight());
    QCOMPARE(engine.activePiece().x, startX);

    const int scoreBefore = engine.score();
    QVERIFY(engine.softDrop());
    QCOMPARE(engine.activePiece().y, startY + 1);
    QCOMPARE(engine.score(), scoreBefore + 1);

    QVERIFY(engine.rotateClockwise());
    QCOMPARE(engine.activePiece().rotation, 1);

    QVERIFY(engine.rotateCounterClockwise());
    QCOMPARE(engine.activePiece().rotation, 0);

    // Swap to O-piece via hold and verify O-piece rotation is a no-op.
    QVERIFY(engine.hold());
    QCOMPARE(engine.activePiece().type, PieceType::O);
    QSignalSpy rotateSpy(&engine, &Engine::pieceRotated);
    QVERIFY(!engine.rotateClockwise());
    QCOMPARE(rotateSpy.count(), 0);
}

void TestEngine::holdFirstAndSubsequentSwaps()
{
    Engine engine(fastConfig());
    engine.setSeed(7);
    engine.start(Engine::Mode::Endless);

    QSignalSpy movedSpy(&engine, &Engine::pieceMoved);
    const PieceType firstType = engine.activePiece().type;
    const int queuedNext = engine.nextPiece();

    QVERIFY(engine.canHold());
    QVERIFY(engine.hold());
    QCOMPARE(engine.holdPiece(), pieceId(firstType));
    QCOMPARE(pieceId(engine.activePiece().type), queuedNext);
    QCOMPARE(movedSpy.count(), 1);
    QVERIFY(!engine.canHold());
    QVERIFY(!engine.hold());

    // Locking the piece re-enables hold; second swap returns the original piece.
    engine.hardDrop();
    QVERIFY(engine.canHold());

    const PieceType thirdType = engine.activePiece().type;
    QVERIFY(engine.hold());
    QCOMPARE(engine.holdPiece(), pieceId(thirdType));
    QCOMPARE(engine.activePiece().type, firstType);
    QCOMPARE(movedSpy.count(), 2);
}

void TestEngine::lineClearScoringComboAndLevelUp()
{
    // Level rises every 4 lines so two consecutive Double clears test combo + level-up.
    Engine engine(fastConfig({.linesPerLevel = 4}));
    engine.setPieceGenerator(constantPiece(PieceType::O));
    engine.start(Engine::Mode::Endless);

    QSignalSpy clearedSpy(&engine, &Engine::linesCleared);
    QSignalSpy levelUpSpy(&engine, &Engine::levelUp);

    clearDoubleWithO(engine, false);
    QCOMPARE(engine.state(), Engine::State::LineClearing);
    QCOMPARE(clearedSpy.count(), 1);
    QCOMPARE(clearedSpy.at(0).at(0).toInt(), 2);
    QCOMPARE(clearedSpy.at(0).at(1).toInt(), 0);      // first clear -> combo 0
    QCOMPARE(clearedSpy.at(0).at(2).toBool(), false); // normal lock clear, not Pulse

    // BoardModel must mark the bottom row as clearing during the animation delay.
    const QModelIndex bottomCell = engine.boardModel()->index(19 * Board::Columns);
    QCOMPARE(engine.boardModel()->data(bottomCell, BoardModel::IsClearingRole).toBool(), true);

    QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);
    QCOMPARE(engine.lines(), 2);
    QCOMPARE(engine.pulseCharge(), 2);
    const int scoreAfterFirstDouble = engine.score();
    QVERIFY(scoreAfterFirstDouble >= 300);

    // Clear a second Double to reach 4 lines -> Level 2 and full Pulse charge.
    clearDoubleWithO(engine, true);
    QCOMPARE(engine.lines(), 4);
    QCOMPARE(engine.level(), 2);
    QCOMPARE(levelUpSpy.count(), 1);
    QCOMPARE(engine.pulseCharge(), 4);
    QVERIFY(engine.pulseReady());
}

void TestEngine::sprint40VictoryTimingWithoutSpuriousLevelUp()
{
    // Sprint target equals linesPerLevel (4) so winning on line 4 must not emit levelUp.
    Engine engine(fastConfig({.sprintTargetLines = 4, .linesPerLevel = 4}));
    engine.setPieceGenerator(constantPiece(PieceType::O));

    QCOMPARE(engine.sprintTargetLines(), 4);
    engine.start(Engine::Mode::Sprint40);
    QCOMPARE(engine.lines(), 0);

    QSignalSpy wonSpy(&engine, &Engine::won);
    QSignalSpy levelUpSpy(&engine, &Engine::levelUp);

    QTest::qWait(30);
    clearDoubleWithO(engine, true);
    QCOMPARE(engine.lines(), 2);

    clearDoubleWithO(engine, false);
    // Stopwatch freezes as soon as the winning line clear begins.
    const int frozenElapsed = engine.elapsedMs();
    QVERIFY(frozenElapsed > 0);

    QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Victory, 500);
    QCOMPARE(engine.lines(), 4);
    QCOMPARE(wonSpy.count(), 1);
    QCOMPARE(wonSpy.at(0).at(0).toInt(), frozenElapsed);
    QCOMPARE(engine.elapsedMs(), frozenElapsed);
    QCOMPARE(levelUpSpy.count(), 0);

    // Stopwatch must remain stopped after victory.
    QTest::qWait(40);
    QCOMPARE(engine.elapsedMs(), frozenElapsed);
}

void TestEngine::pausePreservesRemainingTimersAndFreezesStopwatch()
{
    Engine engine(fastConfig({.lockDelayMs = 100}));
    engine.setPieceGenerator(constantPiece(PieceType::O));
    engine.start(Engine::Mode::Sprint40);

    QTest::qWait(35);
    while (engine.softDrop()) {
    }

    QSignalSpy lockSpy(&engine, &Engine::pieceLocked);
    engine.setPaused(true);
    QCOMPARE(engine.state(), Engine::State::Paused);
    const int pausedElapsed = engine.elapsedMs();
    QVERIFY(pausedElapsed > 0);

    // Wait past lockDelayMs: neither stopwatch nor lock timer may advance while paused.
    QTest::qWait(150);
    QCOMPARE(engine.elapsedMs(), pausedElapsed);
    QCOMPARE(lockSpy.count(), 0);

    // Unpausing resumes both the preserved lock delay and the stopwatch.
    engine.setPaused(false);
    QCOMPARE(engine.state(), Engine::State::Playing);
    QTRY_COMPARE_WITH_TIMEOUT(lockSpy.count(), 1, 500);
    QVERIFY(engine.elapsedMs() > pausedElapsed);
}

void TestEngine::pauseDuringLineClearingTransitionsOnce()
{
    Engine engine(fastConfig());
    engine.setPieceGenerator(constantPiece(PieceType::O));
    engine.start(Engine::Mode::Endless);

    clearDoubleWithO(engine, false);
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
    Engine engine(fastConfig({.lockDelayMs = 300}));
    engine.setPieceGenerator(constantPiece(PieceType::T));
    engine.start(Engine::Mode::Endless);

    // Soft-drop T-piece all the way to the floor so it is grounded.
    while (engine.softDrop()) {
    }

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
    Engine engine(fastConfig({.pulseChargeTarget = 2}));
    setupPulseCascadeBoard(engine, 1, 1, true);

    QCOMPARE(engine.activePiece().type, PieceType::T);
    QVERIFY(engine.pulseAvailable());

    const PieceState activeBefore = engine.activePiece();
    const int scoreBefore = engine.score();
    QSignalSpy pulseSpy(&engine, &Engine::pulseTriggered);
    QSignalSpy clearSpy(&engine, &Engine::linesCleared);

    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.pulseCharge(), 0);
    QCOMPARE(engine.state(), Engine::State::LineClearing);
    QCOMPARE(pulseSpy.count(), 1);
    QCOMPARE(pulseSpy.at(0).at(0).toInt(), 2); // 2 cascade rows formed
    QCOMPARE(clearSpy.count(), 1);
    QCOMPARE(clearSpy.at(0).at(2).toBool(), true); // flagged as fromPulse

    // Wait for real clear timer: awards Double (300) + Pulse bonus (2 * 150), preserves active T,
    // no self-charge.
    QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);
    QCOMPARE(engine.lines(), 4);
    QCOMPARE(engine.score(), scoreBefore + 300 + 300);
    QCOMPARE(engine.pulseCharge(), 0);
    QCOMPARE(engine.activePiece().type, activeBefore.type);
    QCOMPARE(engine.activePiece().x, activeBefore.x);
}

void TestEngine::gravityPulseLiftsOverlappedActivePieceAboveCollapsedOverhang()
{
    // 5 O's (charge Pulse to 2/2), 2 O's at cols 2..3 (rows 16..19), horizontal I overhang at row
    // 15, then O tucked under it.
    Engine engine(fastConfig({.pulseChargeTarget = 2}));
    engine.setPieceGenerator(scriptedPiecesWithLeadingOs(7, {PieceType::I, PieceType::O}));
    engine.start(Engine::Mode::Endless);

    clearDoubleWithO(engine, true);
    dropAtColumn(engine, 2); // cols 2..3, rows 18..19
    dropAtColumn(engine, 2); // cols 2..3, rows 16..17
    dropAtColumn(engine, 3); // horizontal I rests on (3, 16) -> row 15, cols 3..6 (cave underneath)

    // Move the active O-piece past the right edge of the I, drop to floor, then slide left into the
    // cave.
    QCOMPARE(engine.activePiece().type, PieceType::O);
    while (engine.activePiece().x < 6 && engine.moveRight()) {
    }
    while (engine.softDrop()) {
    }
    while (engine.activePiece().x > 3 && engine.moveLeft()) {
    }
    QCOMPARE(engine.activePiece().x, 3);
    QCOMPARE(engine.activePiece().y, 18);

    QVERIFY(engine.pulseAvailable());
    QVERIFY(engine.triggerPulse());

    // Collapsed I cells moved to row 19; active O-piece must be lifted out of overlap.
    QVERIFY(engine.board().canPlace(engine.activePiece()));
    QCOMPARE(engine.board().cellAt(4, 19), PieceType::I);
    QCOMPARE(engine.board().cellAt(5, 19), PieceType::I);
    QCOMPARE(engine.activePiece().y, 17);
}

void TestEngine::gravityPulseSkylineOverlapLiftsToExactMaxLimit()
{
    // 5 O's charge Pulse, 18 O's fill cols 6..9 rows 2..19, Z at col 7 creates a single-cell
    // overhang at (7, 0) above gap (7, 1), then I(rot 2) tucks into (4..7, 1) at y = -1.
    Engine engine(fastConfig({.pulseChargeTarget = 2}));
    engine.setPieceGenerator(scriptedPiecesWithLeadingOs(23, {PieceType::Z, PieceType::I}));
    engine.start(Engine::Mode::Endless);

    clearDoubleWithO(engine, true);
    for (int i = 0; i < 9; ++i) {
        dropAtColumn(engine, 6);
    }
    for (int i = 0; i < 9; ++i) {
        dropAtColumn(engine, 8);
    }
    dropAtColumn(engine, 7); // Z locks at (7,0), (8,0), (8,1), (9,1) leaving gap (7,1)
    QCOMPARE(engine.state(), Engine::State::Playing);
    QCOMPARE(engine.board().cellAt(7, 0), PieceType::Z);
    QCOMPARE(engine.board().cellAt(7, 1), PieceType::None);

    // Rotate I twice to rot 2 (local y = 2 -> board row 1 at y = -1) and tuck into (7, 1).
    QCOMPARE(engine.activePiece().type, PieceType::I);
    QVERIFY(engine.rotateClockwise());
    QVERIFY(engine.rotateClockwise());
    QVERIFY(engine.moveRight());
    QCOMPARE(engine.activePiece().x, 4);
    QCOMPARE(engine.activePiece().y, -1);

    QVERIFY(engine.pulseAvailable());
    QVERIFY(engine.triggerPulse());

    // Overhang (7, 0) drops to (7, 1); active I(rot 2) lifts to exact MaxOverlapLiftY (-2)
    // so its cells sit flush on board row 0 without exceeding the lift cap.
    QCOMPARE(engine.state(), Engine::State::Playing);
    QVERIFY(engine.board().canPlace(engine.activePiece()));
    QCOMPARE(engine.board().cellAt(7, 1), PieceType::Z);
    QCOMPARE(engine.board().cellAt(7, 0), PieceType::None);
    QCOMPARE(engine.activePiece().y, -2);
}

void TestEngine::gravityPulseFiveLineCascadeScoresAboveQuad()
{
    // 3 layers (6 rows in cols 0..7) + L(rot 2) overhang + 2 O's -> 5 floating rows in cols 8..9.
    Engine engine(fastConfig({.linesPerLevel = 20, .pulseChargeTarget = 2}));
    setupPulseCascadeBoard(engine, 3, 2);

    const int scoreBefore = engine.score();
    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.state(), Engine::State::LineClearing);
    QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);

    // Base for 5 rows (800 + 300 = 1100) + Pulse bonus (5 * 150 = 750) at level 1.
    QCOMPARE(engine.lines(), 7);
    QCOMPARE(engine.score(), scoreBefore + 1100 + 750);
}

void TestEngine::gravityPulseNonCascadeSupportDropStopsLockTimer()
{
    // Non-cascade Pulse removes support under a grounded O-piece, stopping the real lock timer.
    Engine engine(fastConfig({.lockDelayMs = 50, .pulseChargeTarget = 2}));
    engine.setPieceGenerator(scriptedPiecesWithLeadingOs(6, {PieceType::I, PieceType::O}));
    engine.start(Engine::Mode::Endless);

    clearDoubleWithO(engine, true);
    dropAtColumn(engine, 2); // cols 2..3, rows 18..19
    dropAtColumn(engine, 3); // horizontal I rests on (3, 18) -> row 17, cols 3..6

    // Ground the next O-piece directly on top of the overhanging I (starts 50 ms lock timer).
    while (engine.softDrop()) {
    }

    QSignalSpy lockSpy(&engine, &Engine::pieceLocked);
    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.state(), Engine::State::Playing);
    QTest::qWait(80); // longer than 50 ms lockDelayMs: must NOT lock because support fell away
    QCOMPARE(lockSpy.count(), 0);
}

void TestEngine::gravityPulsePauseDuringCascadePreservesActivePiece()
{
    Engine engine(fastConfig({.pulseChargeTarget = 2}));
    setupPulseCascadeBoard(engine, 1, 1);

    QCOMPARE(engine.activePiece().type, PieceType::T);
    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.state(), Engine::State::LineClearing);

    QSignalSpy stateSpy(&engine, &Engine::stateChanged);
    engine.togglePause();
    QCOMPARE(engine.state(), Engine::State::Paused);
    QCOMPARE(stateSpy.count(), 1);
    QVERIFY(!engine.pulseAvailable());
    QCOMPARE(engine.activePiece().type, PieceType::T);
}

void TestEngine::stopResetsSessionState()
{
    Engine engine(fastConfig());
    engine.setSeed(77);
    engine.start(Engine::Mode::Endless);
    engine.hardDrop();
    QVERIFY(engine.score() > 0);

    engine.stop();
    QCOMPARE(engine.state(), Engine::State::Idle);
    QCOMPARE(engine.score(), 0);
    QCOMPARE(engine.level(), 1);
    QCOMPARE(engine.lines(), 0);
    QCOMPARE(engine.combo(), 0);
    QCOMPARE(engine.holdPiece(), 0);
    QCOMPARE(engine.nextPiece(), 0);
    QCOMPARE(engine.pulseCharge(), 0);
    QCOMPARE(engine.elapsedMs(), 0);
}

void TestEngine::startEmitsNextPieceChangedEvenForConstantPiece()
{
    Engine engine(fastConfig());
    engine.setPieceGenerator(constantPiece(PieceType::O));

    QSignalSpy nextSpy(&engine, &Engine::nextPieceChanged);
    engine.start(Engine::Mode::Endless);
    QCOMPARE(engine.nextPiece(), pieceId(PieceType::O));
    QCOMPARE(nextSpy.count(), 1);

    // Restarting with the exact same upcoming piece must not emit a spurious signal.
    engine.restart();
    QCOMPARE(engine.nextPiece(), pieceId(PieceType::O));
    QCOMPARE(nextSpy.count(), 1);
}

void TestEngine::clockTimerOnlyTicksInSprintMode()
{
    Engine engine(fastConfig());
    engine.setSeed(19);

    QSignalSpy endlessClockSpy(&engine, &Engine::elapsedMsChanged);
    engine.start(Engine::Mode::Endless);
    QTest::qWait(140);
    QCOMPARE(endlessClockSpy.count(), 0);

    QSignalSpy sprintClockSpy(&engine, &Engine::elapsedMsChanged);
    engine.start(Engine::Mode::Sprint40);
    QTRY_VERIFY_WITH_TIMEOUT(sprintClockSpy.count() >= 1, 500);
}

void TestEngine::topOutTransitionsToOver()
{
    Engine engine(fastConfig());
    engine.setSeed(2026);
    engine.start(Engine::Mode::Endless);

    QSignalSpy endedSpy(&engine, &Engine::ended);
    for (int i = 0; i < 40 && engine.state() != Engine::State::Over; ++i) {
        engine.hardDrop();
        if (engine.state() == Engine::State::LineClearing) {
            QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);
        }
    }

    QCOMPARE(engine.state(), Engine::State::Over);
    QCOMPARE(endedSpy.count(), 1);
}

void TestEngine::invalidConfigIsClampedSafely()
{
    Engine::Config badConfig;
    badConfig.lockDelayMs = -50;
    badConfig.lineClearDelayMs = -10;
    badConfig.sprintTargetLines = 0;
    badConfig.linesPerLevel = 0;
    badConfig.pulseChargeTarget = -3;

    Engine engine(badConfig);
    QCOMPARE(engine.sprintTargetLines(), 1);
    QCOMPARE(engine.pulseTarget(), 1);

    engine.setPieceGenerator(constantPiece(PieceType::O));
    engine.start(Engine::Mode::Endless);
    clearDoubleWithO(engine, true);
    QCOMPARE(engine.lines(), 2);
    QCOMPARE(engine.level(), 3);
    QCOMPARE(engine.pulseCharge(), 1);
    QVERIFY(engine.pulseReady());
}

QTEST_GUILESS_MAIN(TestEngine)
#include "TestEngine.moc"
