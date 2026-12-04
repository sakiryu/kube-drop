#pragma once

#include "core/Board.h"
#include "model/BoardModel.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <cstdint>
#include <deque>
#include <random>
#include <vector>

namespace KubeDrop {

/*!
    \class KubeDrop::Engine
    \brief Single QML-exposed controller driving the KubeDrop simulation loop.

    Engine coordinates the 7-bag piece generator, SRS rotation with wall kicks,
    lock delay, gravity timing, Hold/Next slots, scoring, and Endless/Sprint40
    modes. QML interacts exclusively through its properties, invokable actions,
    and feedback signals.
*/
class Engine : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(KubeDrop::BoardModel *boardModel READ boardModel CONSTANT)
    Q_PROPERTY(int columns READ columns CONSTANT)
    Q_PROPERTY(int rows READ rows CONSTANT)
    Q_PROPERTY(int targetLines READ targetLines CONSTANT)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(Mode mode READ mode NOTIFY modeChanged)
    Q_PROPERTY(int score READ score NOTIFY scoreChanged)
    Q_PROPERTY(int level READ level NOTIFY levelChanged)
    Q_PROPERTY(int lines READ lines NOTIFY linesChanged)
    Q_PROPERTY(int remainingLines READ remainingLines NOTIFY linesChanged)
    Q_PROPERTY(int elapsedMs READ elapsedMs NOTIFY elapsedMsChanged)
    Q_PROPERTY(int nextPiece READ nextPiece NOTIFY nextPieceChanged)
    Q_PROPERTY(int holdPiece READ holdPiece NOTIFY holdPieceChanged)
    Q_PROPERTY(bool canHold READ canHold NOTIFY canHoldChanged)
    Q_PROPERTY(int combo READ combo NOTIFY comboChanged)

public:
    enum class State { Idle, Playing, Paused, LineClearing, Over, Victory };
    Q_ENUM(State)

    enum class Mode { Endless, Sprint40 };
    Q_ENUM(Mode)

    static constexpr int kSprintTargetLines = 40;
    static constexpr int kLinesPerLevel = 10;
    static constexpr int kLockDelayMs = 400;
    static constexpr int kLineClearDelayMs = 220;
    static constexpr int kMaxLockResets = 12;

    explicit Engine(QObject *parent = nullptr);

    BoardModel *boardModel();
    int columns() const noexcept;
    int rows() const noexcept;
    int targetLines() const noexcept;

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

    // Deterministic helpers intended for unit tests.
    void setSeed(std::uint32_t seed);
    void stepGravity();
    void completePendingLineClear();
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
    void comboChanged();

    void pieceMoved();
    void pieceRotated();
    void pieceLocked(int dropDistance, bool hardDropped);
    void linesCleared(int count, int combo, const QVariantList &rows);
    void levelUp(int newLevel);
    void ended(int finalScore, int totalLines);
    void won(int elapsedMs, int finalScore);

private:
    static int gravityIntervalMs(int level) noexcept;
    static int lineClearPoints(int count, int level) noexcept;

    void setState(State newState);
    void setScore(int newScore);
    void setLevel(int newLevel);
    void setLines(int newLines);
    void setCombo(int newCombo);
    void setCanHold(bool allowed);

    void refillBag();
    PieceType takeNextPiece();
    bool spawnNextPiece();
    bool tryMove(int dx, int dy);
    bool tryRotate(int delta);
    bool isGrounded() const;
    void refreshLockTimer(bool resetGrace);
    void lockActivePiece(int dropDistance, bool hardDropped);
    void finishLineClear();
    void syncModel();
    void stopTimers();

    Board m_board;
    BoardModel m_boardModel;

    QTimer m_gravityTimer;
    QTimer m_lockTimer;
    QTimer m_clearTimer;
    QTimer m_clockTimer;

    std::mt19937 m_rng;
    std::deque<PieceType> m_bag;

    State m_state = State::Idle;
    Mode m_mode = Mode::Endless;

    PieceState m_activePiece{};
    PieceType m_holdPiece = PieceType::None;
    bool m_canHold = true;
    int m_lockResets = 0;

    std::vector<int> m_pendingClearRows;

    int m_score = 0;
    int m_level = 1;
    int m_lines = 0;
    int m_combo = -1;
    int m_elapsedMs = 0;
};

} // namespace KubeDrop
