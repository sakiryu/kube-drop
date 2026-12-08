#pragma once

#include "Board.h"
#include "BoardModel.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <cstdint>
#include <deque>
#include <functional>
#include <random>
#include <vector>

namespace KubeDrop {

class Engine : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(KubeDrop::BoardModel *boardModel READ boardModel CONSTANT FINAL)
    Q_PROPERTY(int columns READ columns CONSTANT FINAL)
    Q_PROPERTY(int rows READ rows CONSTANT FINAL)
    Q_PROPERTY(State state READ state NOTIFY stateChanged FINAL)
    Q_PROPERTY(Mode mode READ mode NOTIFY modeChanged FINAL)
    Q_PROPERTY(int score READ score NOTIFY scoreChanged FINAL)
    Q_PROPERTY(int level READ level NOTIFY levelChanged FINAL)
    Q_PROPERTY(int lines READ lines NOTIFY linesChanged FINAL)
    Q_PROPERTY(int sprintTargetLines READ sprintTargetLines CONSTANT FINAL)
    Q_PROPERTY(int elapsedMs READ elapsedMs NOTIFY elapsedMsChanged FINAL)
    Q_PROPERTY(int nextPiece READ nextPiece NOTIFY nextPieceChanged FINAL)
    Q_PROPERTY(int holdPiece READ holdPiece NOTIFY holdPieceChanged FINAL)
    Q_PROPERTY(bool canHold READ canHold NOTIFY canHoldChanged FINAL)
    Q_PROPERTY(int pulseCharge READ pulseCharge NOTIFY pulseChanged FINAL)
    Q_PROPERTY(int pulseTarget READ pulseTarget CONSTANT FINAL)
    Q_PROPERTY(bool pulseReady READ pulseReady NOTIFY pulseChanged FINAL)
    Q_PROPERTY(bool pulseAvailable READ pulseAvailable NOTIFY pulseChanged FINAL)

public:
    enum class State { Idle, Playing, Paused, LineClearing, Over, Victory };
    Q_ENUM(State)

    enum class Mode { Endless, Sprint40 };
    Q_ENUM(Mode)

    static constexpr int SprintTargetLines = 40;
    static constexpr int LinesPerLevel = 10;
    static constexpr int PulseChargeTarget = 4;
    static constexpr int LockDelayMs = 400;
    static constexpr int LineClearDelayMs = 220;
    static constexpr int MaxLockResets = 12;

    struct Config
    {
        int lockDelayMs = LockDelayMs;
        int lineClearDelayMs = LineClearDelayMs;
        int sprintTargetLines = SprintTargetLines;
        int linesPerLevel = LinesPerLevel;
        int pulseChargeTarget = PulseChargeTarget;
    };

    using PieceGenerator = std::function<PieceType()>;

    explicit Engine(QObject *parent = nullptr);
    explicit Engine(const Config &config, QObject *parent = nullptr);

    BoardModel *boardModel() const noexcept;
    int columns() const noexcept;
    int rows() const noexcept;

    State state() const noexcept;
    Mode mode() const noexcept;
    int score() const noexcept;
    int level() const noexcept;
    int lines() const noexcept;
    int sprintTargetLines() const noexcept;
    int elapsedMs() const noexcept;
    int nextPiece() const noexcept;
    int holdPiece() const noexcept;
    bool canHold() const noexcept;
    int combo() const noexcept;
    int pulseCharge() const noexcept;
    int pulseTarget() const noexcept;
    bool pulseReady() const noexcept;
    bool pulseAvailable() const noexcept;

    Q_INVOKABLE void start(Mode mode = Mode::Endless);
    Q_INVOKABLE void restart();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void setPaused(bool paused);

    Q_INVOKABLE bool moveLeft();
    Q_INVOKABLE bool moveRight();
    Q_INVOKABLE bool softDrop();
    Q_INVOKABLE void hardDrop();
    Q_INVOKABLE bool rotateClockwise();
    Q_INVOKABLE bool rotateCounterClockwise();
    Q_INVOKABLE bool hold();
    Q_INVOKABLE bool triggerPulse();

    void setSeed(std::uint32_t seed);
    void setPieceGenerator(PieceGenerator generator);
    const Board &board() const noexcept;
    PieceState activePiece() const noexcept;

signals:
    void stateChanged();
    void modeChanged();
    void scoreChanged();
    void levelChanged();
    void linesChanged();
    void elapsedMsChanged();
    void nextPieceChanged();
    void holdPieceChanged();
    void canHoldChanged();
    void pulseChanged();

    void pieceMoved();
    void pieceRotated();
    void pieceLocked(int dropDistance, bool hardDropped);
    void pulseTriggered(int cascadeLines);
    void linesCleared(int count, int combo, bool fromPulse);
    void levelUp(int newLevel);
    void ended(int finalScore, int totalLines);
    void won(int elapsedMs);

private:
    enum class ClearSource { PieceLock, GravityPulse };
    enum class AfterClear { Resume, Pause };

    struct ClearOutcome
    {
        State nextState = State::Playing;
        bool didLevelUp = false;
        int nextPulseCharge = 0;
    };

    static Config sanitizeConfig(Config config) noexcept;
    static int gravityIntervalMs(int level) noexcept;
    static int lineClearPoints(int count, int level) noexcept;

    template <typename T>
    void setProperty(T &field, T value, void (Engine::*signal)())
    {
        if (field == value) {
            return;
        }
        field = value;
        emit (this->*signal)();
    }

    bool computePulseAvailable(int charge) const;
    void setPulseCharge(int charge);
    void updatePulseAvailability();
    void notifyNextPieceIfChanged(int prevNext);

    void resetSession(Mode newMode);
    bool haltRound(State finalState);
    void endWithTopOut();
    void ensureBagReady();
    void refillBag();
    PieceType popNextPiece();
    PieceType takeNextPiece();
    bool spawnPieceType(PieceType type);
    void applyActivePiece(const PieceState &candidate);
    bool resolveActivePieceOverlap();
    bool moveHorizontal(int dx);
    bool tryMove(int dx, int dy);
    bool tryRotate(int delta);
    bool isGrounded() const;
    void syncLockTimer();
    bool handleGroundedManipulation();
    void stepGravity();
    void lockActivePiece(int dropDistance = 0, bool hardDropped = false);
    int beginLineClear(ClearSource source);
    ClearOutcome applyClearRewards(int clearedCount, ClearSource source);
    void finishLineClear(AfterClear afterClear = AfterClear::Resume);
    void startStopwatch();
    void pauseStopwatch();
    void resetStopwatch();
    void syncModel();
    void stopTimers();

    Config m_config;
    Board m_board;
    BoardModel *m_boardModel = nullptr;

    QTimer m_gravityTimer;
    QTimer m_lockTimer;
    QTimer m_clearTimer;
    QTimer m_clockTimer;
    QElapsedTimer m_stopwatch;

    std::mt19937 m_rng;
    PieceGenerator m_pieceGenerator;
    std::deque<PieceType> m_bag;

    State m_state = State::Idle;
    Mode m_mode = Mode::Endless;

    PieceState m_activePiece{};
    PieceType m_holdPiece = PieceType::None;
    bool m_canHold = true;
    int m_lockResets = 0;   // manipulation resets since reaching m_lowestPieceY (max MaxLockResets)
    int m_lowestPieceY = 0; // deepest row reached by the active piece; descending resets lock count
    int m_remainingGravityMs = 0;
    int m_remainingLockMs = 0;

    std::vector<int> m_pendingClearRows;

    int m_score = 0;
    int m_level = 1;
    int m_lines = 0;
    int m_combo = -1; // -1 = no streak, 0 = first clear, >= 1 = consecutive combo
    int m_pulseCharge = 0;
    bool m_pulseAvailable = false;
    ClearSource m_clearSource = ClearSource::PieceLock;
    int m_accumulatedElapsedMs = 0;
};

} // namespace KubeDrop
