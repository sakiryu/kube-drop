#include "Engine.h"

#include <QAbstractItemModelTester>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSet>
#include <QSignalSpy>
#include <QtTest/QtTest>

#include <deque>
#include <memory>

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
    void gravityPulsePauseDuringCascadeAndNonCascadeSupportDrop();
    void stopResetsSessionStateCleanly();
    void topOutTransitionsToOver();

private:
    static Engine::Config fastConfig(int sprintTarget = 4, int linesPerLevel = 4,
                                     int pulseTarget = 4, int lockDelayMs = 60);
    static Engine::PieceGenerator constantPiece(PieceType type);
    static Engine::PieceGenerator scriptedPieces(std::initializer_list<PieceType> sequence,
                                                 PieceType fallback = PieceType::O);
    static void dropAt(Engine &engine, int targetX, int cwRotations = 0);
    static void clearDoubleWithO(Engine &engine, bool waitUntilPlaying = true);
};

Engine::Config TestEngine::fastConfig(int sprintTarget, int linesPerLevel, int pulseTarget,
                                      int lockDelayMs)
{
    Engine::Config config;
    config.lockDelayMs = lockDelayMs;
    config.lineClearDelayMs = 10;
    config.sprintTargetLines = sprintTarget;
    config.linesPerLevel = linesPerLevel;
    config.pulseChargeTarget = pulseTarget;
    return config;
}

Engine::PieceGenerator TestEngine::constantPiece(PieceType type)
{
    return [type]() { return type; };
}

Engine::PieceGenerator TestEngine::scriptedPieces(std::initializer_list<PieceType> sequence,
                                                  PieceType fallback)
{
    auto queue = std::make_shared<std::deque<PieceType>>(sequence);
    return [queue, fallback]() {
        if (queue->empty()) {
            return fallback;
        }
        const PieceType next = queue->front();
        queue->pop_front();
        return next;
    };
}

void TestEngine::dropAt(Engine &engine, int targetX, int cwRotations)
{
    for (int i = 0; i < cwRotations; ++i) {
        engine.rotateClockwise();
    }
    while (engine.activePiece().x > targetX && engine.moveLeft()) {
    }
    while (engine.activePiece().x < targetX && engine.moveRight()) {
    }
    engine.hardDrop();
}

void TestEngine::clearDoubleWithO(Engine &engine, bool waitUntilPlaying)
{
    // Five O-pieces (each 2 columns wide) fill rows 18 and 19 cleanly across columns 0..9.
    for (int x : {-1, 1, 3, 5, 7}) {
        dropAt(engine, x);
    }
    if (waitUntilPlaying) {
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);
    }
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
        QSet<int> seen;
        for (int i = 0; i < PieceTypeCount; ++i) {
            seen.insert(static_cast<int>(engine.activePiece().type));
            // Spread drops across columns so 14 pieces never top out.
            dropAt(engine, (i % 3) * 3);
            if (engine.state() == Engine::State::LineClearing) {
                QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);
            }
        }
        QCOMPARE(seen.size(), PieceTypeCount);
        QVERIFY(!seen.contains(static_cast<int>(PieceType::None)));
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

    // Swap to O-piece via hold and verify O-piece rotation short-circuits cleanly.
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
    const int firstType = static_cast<int>(engine.activePiece().type);
    const int queuedNext = engine.nextPiece();

    QVERIFY(engine.canHold());
    QVERIFY(engine.hold());
    QCOMPARE(engine.holdPiece(), firstType);
    QCOMPARE(static_cast<int>(engine.activePiece().type), queuedNext);
    QCOMPARE(movedSpy.count(), 1);
    QVERIFY(!engine.canHold());
    QVERIFY(!engine.hold());

    // Locking the piece re-enables hold; second swap returns the original piece.
    engine.hardDrop();
    QVERIFY(engine.canHold());

    const int thirdType = static_cast<int>(engine.activePiece().type);
    QVERIFY(engine.hold());
    QCOMPARE(engine.holdPiece(), thirdType);
    QCOMPARE(static_cast<int>(engine.activePiece().type), firstType);
    QCOMPARE(movedSpy.count(), 2);
}

void TestEngine::lineClearScoringComboAndLevelUp()
{
    // Level rises every 4 lines so two consecutive Double clears test combo + level-up.
    Engine engine(fastConfig(40, 4, 4));
    engine.setPieceGenerator(constantPiece(PieceType::O));
    engine.start(Engine::Mode::Endless);

    QSignalSpy clearedSpy(&engine, &Engine::linesCleared);
    QSignalSpy levelUpSpy(&engine, &Engine::levelUp);

    clearDoubleWithO(engine, false);
    QCOMPARE(engine.state(), Engine::State::LineClearing);
    QCOMPARE(clearedSpy.count(), 1);
    QCOMPARE(clearedSpy.at(0).at(0).toInt(), 2);
    QCOMPARE(clearedSpy.at(0).at(1).toInt(), 0); // first clear -> combo 0

    // BoardModel must mark the bottom row as clearing during the animation delay.
    const QModelIndex bottomCell = engine.boardModel()->index(19 * Board::Columns);
    QCOMPARE(engine.boardModel()->data(bottomCell, BoardModel::IsClearingRole).toBool(), true);

    QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);
    QCOMPARE(engine.lines(), 2);
    QCOMPARE(engine.pulseCharge(), 2);
    const int scoreAfterFirstDouble = engine.score();
    QVERIFY(scoreAfterFirstDouble >= 300);

    // Clear a second Double cleanly to reach 4 lines -> Level 2 and full Pulse charge.
    clearDoubleWithO(engine, true);
    QCOMPARE(engine.lines(), 4);
    QCOMPARE(engine.level(), 2);
    QCOMPARE(levelUpSpy.count(), 1);
    QCOMPARE(engine.pulseCharge(), 4);
    QVERIFY(engine.pulseReady());
}

void TestEngine::sprint40RemainingLinesAndVictoryWithoutSpuriousLevelUp()
{
    // Sprint target equals linesPerLevel (4) so winning on line 4 must not emit levelUp.
    Engine engine(fastConfig(4, 4, 4));
    engine.setPieceGenerator(constantPiece(PieceType::O));

    QSignalSpy remainingSpy(&engine, &Engine::remainingLinesChanged);
    engine.start(Engine::Mode::Sprint40);
    QCOMPARE(engine.remainingLines(), 4);
    QCOMPARE(remainingSpy.count(), 1);

    QSignalSpy wonSpy(&engine, &Engine::won);
    QSignalSpy levelUpSpy(&engine, &Engine::levelUp);

    clearDoubleWithO(engine, true);
    QCOMPARE(engine.remainingLines(), 2);

    clearDoubleWithO(engine, false);
    QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Victory, 500);
    QCOMPARE(engine.remainingLines(), 0);
    QCOMPARE(wonSpy.count(), 1);
    QCOMPARE(levelUpSpy.count(), 0);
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
    Engine engine(fastConfig(40, 10, 4, 300));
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
    // 5 O's (Double -> full Pulse with pulseTarget=2), then 4 O's + L(rot 2) overhang + O, then T
    // in flight.
    Engine engine(fastConfig(40, 10, 2));
    engine.setPieceGenerator(scriptedPieces({
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::L,
        PieceType::O,
        PieceType::T,
    }));
    engine.start(Engine::Mode::Endless);

    QCOMPARE(engine.pulseCharge(), 0);
    QVERIFY(!engine.pulseReady());
    QVERIFY(!engine.triggerPulse());

    // Clear 2 lines organically -> Pulse is full, but board is flat so triggerPulse refuses
    // cleanly.
    clearDoubleWithO(engine, true);
    QVERIFY(engine.pulseReady());
    QVERIFY(!engine.pulseAvailable());
    QVERIFY(!engine.triggerPulse());
    QCOMPARE(engine.pulseCharge(), 2);

    // Fill cols 0..7 on rows 18..19, then overhang L(rot 2) at x=7 and stack an O on cols 8..9.
    for (int x : {-1, 1, 3, 5}) {
        dropAt(engine, x);
    }
    dropAt(engine, 7, 2); // L rot 2 rests on (7, 18), creating gaps at cols 8..9 rows 18..19
    dropAt(engine, 7, 0); // O stacks directly above the overhang at cols 8..9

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
    QCOMPARE(pulseSpy.at(0).at(1).toInt(), 2); // 2 cascade rows formed
    QCOMPARE(clearSpy.count(), 1);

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
    Engine engine(fastConfig(40, 10, 2));
    engine.setPieceGenerator(scriptedPieces({
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::I,
        PieceType::O,
    }));
    engine.start(Engine::Mode::Endless);

    clearDoubleWithO(engine, true);
    dropAt(engine, 1); // cols 2..3, rows 18..19
    dropAt(engine, 1); // cols 2..3, rows 16..17
    dropAt(engine, 3); // horizontal I rests on (3, 16) -> row 15, cols 3..6 (cave underneath!)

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

    // Collapsed I cells moved to row 19; active O-piece must be lifted cleanly out of overlap.
    QVERIFY(engine.board().canPlace(engine.activePiece()));
    QCOMPARE(engine.board().cellAt(4, 19), PieceType::I);
    QCOMPARE(engine.board().cellAt(5, 19), PieceType::I);
    QCOMPARE(engine.activePiece().y, 17);
}

void TestEngine::gravityPulseFiveLineCascadeScoresAboveQuad()
{
    // Build 6 filled rows in cols 0..7 (3 layers of 4 O's), L(rot 2) overhang + 2 O's -> 5 blocks
    // in cols 8..9.
    Engine engine(fastConfig(40, 20, 2));
    engine.setPieceGenerator(scriptedPieces({
        PieceType::O, PieceType::O, PieceType::O, PieceType::O,
        PieceType::O,                                           // Double -> full Pulse
        PieceType::O, PieceType::O, PieceType::O, PieceType::O, // rows 18..19, cols 0..7
        PieceType::O, PieceType::O, PieceType::O, PieceType::O, // rows 16..17, cols 0..7
        PieceType::O, PieceType::O, PieceType::O, PieceType::O, // rows 14..15, cols 0..7
        PieceType::L, PieceType::O, PieceType::O, PieceType::T, // 5 floating rows in cols 8..9
    }));
    engine.start(Engine::Mode::Endless);

    clearDoubleWithO(engine, true);
    for (int layer = 0; layer < 3; ++layer) {
        for (int x : {-1, 1, 3, 5}) {
            dropAt(engine, x);
        }
    }
    dropAt(engine, 7, 2); // L rot 2 overhang
    dropAt(engine, 7, 0); // +2 rows in cols 8..9
    dropAt(engine, 7, 0); // +2 rows in cols 8..9 (total 5 floating rows above gap!)

    const int scoreBefore = engine.score();
    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.state(), Engine::State::LineClearing);
    QTRY_COMPARE_WITH_TIMEOUT(engine.state(), Engine::State::Playing, 500);

    // Base for 5 rows (800 + 300 = 1100) + Pulse bonus (5 * 150 = 750) at level 1.
    QCOMPARE(engine.lines(), 7);
    QCOMPARE(engine.score(), scoreBefore + 1100 + 750);
}

void TestEngine::gravityPulsePauseDuringCascadeAndNonCascadeSupportDrop()
{
    // 1. Non-cascade Pulse removes support under a grounded O-piece, stopping the real lock timer.
    Engine engine(fastConfig(40, 10, 2, 50));
    engine.setPieceGenerator(scriptedPieces({
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::I,
        PieceType::O,
    }));
    engine.start(Engine::Mode::Endless);

    clearDoubleWithO(engine, true);
    dropAt(engine, 1); // cols 2..3, rows 18..19
    dropAt(engine, 3); // horizontal I rests on (3, 18) -> row 17, cols 3..6

    // Ground the next O-piece directly on top of the overhanging I (starts 50 ms lock timer).
    while (engine.softDrop()) {
    }

    QSignalSpy lockSpy(&engine, &Engine::pieceLocked);
    QVERIFY(engine.triggerPulse());
    QCOMPARE(engine.state(), Engine::State::Playing);
    QTest::qWait(80); // longer than 50 ms lockDelayMs: must NOT lock because support fell away
    QCOMPARE(lockSpy.count(), 0);

    // 2. Pausing during a Pulse cascade transitions once to Paused and preserves the active piece.
    Engine cascadeEngine(fastConfig(40, 10, 2));
    cascadeEngine.setPieceGenerator(scriptedPieces({
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::O,
        PieceType::L,
        PieceType::O,
        PieceType::T,
    }));
    cascadeEngine.start(Engine::Mode::Endless);
    clearDoubleWithO(cascadeEngine, true);
    for (int x : {-1, 1, 3, 5}) {
        dropAt(cascadeEngine, x);
    }
    dropAt(cascadeEngine, 7, 2);
    dropAt(cascadeEngine, 7, 0);

    QCOMPARE(cascadeEngine.activePiece().type, PieceType::T);
    QVERIFY(cascadeEngine.triggerPulse());
    QCOMPARE(cascadeEngine.state(), Engine::State::LineClearing);

    QSignalSpy stateSpy(&cascadeEngine, &Engine::stateChanged);
    cascadeEngine.togglePause();
    QCOMPARE(cascadeEngine.state(), Engine::State::Paused);
    QCOMPARE(stateSpy.count(), 1);
    QVERIFY(!cascadeEngine.pulseAvailable());
    QCOMPARE(cascadeEngine.activePiece().type, PieceType::T);
}

void TestEngine::stopResetsSessionStateCleanly()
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

QTEST_GUILESS_MAIN(TestEngine)
#include "TestEngine.moc"
