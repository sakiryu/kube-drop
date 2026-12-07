#pragma once

#include "Board.h"
#include "BoardModel.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantList>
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
    Q_PROPERTY(int remainingLines READ remainingLines NOTIFY remainingLinesChanged FINAL)
    Q_PROPERTY(int elapsedMs READ elapsedMs NOTIFY elapsedMsChanged FINAL)
    Q_PROPERTY(int nextPiece READ nextPiece NOTIFY nextPieceChanged FINAL)
    Q_PROPERTY(int holdPiece READ holdPiece NOTIFY holdPieceChanged FINAL)
    Q_PROPERTY(bool canHold READ canHold NOTIFY canHoldChanged FINAL)
    Q_PROPERTY(int combo READ combo NOTIFY comboChanged FINAL)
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
    int remainingLines() const noexcept;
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
    void remainingLinesChanged();
    void elapsedMsChanged();
    void nextPieceChanged();
    void holdPieceChanged();
    void canHoldChanged();
    void comboChanged();
    void pulseChanged();

    void pieceMoved();
    void pieceRotated();
    void pieceLocked(int dropDistance, bool hardDropped);
    void pulseTriggered(int settledCells, int cascadeLines);
    void linesCleared(int count, int combo, const QVariantList &rows);
    void levelUp(int newLevel);
    void ended(int finalScore, int totalLines);
    void won(int elapsedMs, int finalScore);

private:
    static int gravityIntervalMs(int level) noexcept;
    static int lineClearPoints(int count, int level) noexcept;

    void setScore(int newScore);
    void setLevel(int newLevel);
    void setLines(int newLines);
    void setCombo(int newCombo);
    void setCanHold(bool allowed);
    void setHoldPiece(PieceType piece);
    void setPulseCharge(int charge);
    void updatePulseAvailability();

    void resetSession(Mode newMode);
    void haltRound(State finalState);
    void ensureBagReady();
    void refillBag();
    PieceType takeNextPiece();
    bool spawnPieceType(PieceType type);
    bool resolveActivePieceOverlap();
    bool moveHorizontal(int dx);
    bool tryMove(int dx, int dy);
    bool tryRotate(int delta);
    bool isGrounded() const;
    bool refreshLockTimer(bool isManipulation);
    void stepGravity();
    void lockActivePiece(int dropDistance, bool hardDropped);
    QVariantList beginLineClear(bool isPulseClear);
    void finishLineClear(bool pauseAfter = false);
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
    int m_lockResets = 0;
    int m_lowestPieceY = 0;
    int m_remainingGravityMs = 0;
    int m_remainingLockMs = 0;

    std::vector<int> m_pendingClearRows;

    int m_score = 0;
    int m_level = 1;
    int m_lines = 0;
    int m_combo = -1;
    int m_pulseCharge = 0;
    bool m_pulseAvailable = false;
    bool m_isPulseClear = false;
    int m_accumulatedElapsedMs = 0;
};

} // namespace KubeDrop
