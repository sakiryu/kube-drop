#include "Engine.h"

#include <QRandomGenerator>

#include <algorithm>
#include <array>

namespace KubeDrop {

namespace {

constexpr int ClockNotifyIntervalMs = 50;

} // namespace

/*!
    \class KubeDrop::Engine
    \inmodule KubeDrop
    \brief Single QML-exposed controller driving the KubeDrop simulation loop.

    Engine coordinates the 7-bag piece generator, SRS rotation with wall kicks,
    lock delay, gravity timing, Hold/Next slots, scoring, and Endless/Sprint40
    modes. QML interacts exclusively through its properties, invokable actions,
    and feedback signals.
*/

/*!
    \enum KubeDrop::Engine::State

    Represents the current lifecycle phase of a round.

    \value Idle No round is active.
    \value Playing A piece is actively falling and accepting input.
    \value Paused Timers and input are suspended.
    \value LineClearing Full rows are briefly flashing before collapsing.
    \value Over The stack reached the top boundary.
    \value Victory The Sprint40 target was reached.
*/

/*!
    \enum KubeDrop::Engine::Mode

    Selects the scoring and completion rules for a round.

    \value Endless Play indefinitely for the highest score.
    \value Sprint40 Clear 40 lines as quickly as possible.
*/

Engine::Engine(QObject *parent)
    : QObject(parent)
    , m_boardModel(new BoardModel(this))
    , m_rng(QRandomGenerator::global()->generate())
{
    m_gravityTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_gravityTimer, &QTimer::timeout, this, &Engine::stepGravity);

    m_lockTimer.setSingleShot(true);
    m_lockTimer.setTimerType(Qt::PreciseTimer);
    m_lockTimer.setInterval(LockDelayMs);
    connect(&m_lockTimer, &QTimer::timeout, this, [this]() {
        if (m_state == State::Playing && isGrounded()) {
            lockActivePiece(0, false);
        }
    });

    m_clearTimer.setSingleShot(true);
    m_clearTimer.setTimerType(Qt::PreciseTimer);
    m_clearTimer.setInterval(LineClearDelayMs);
    connect(&m_clearTimer, &QTimer::timeout, this, [this]() { finishLineClear(false); });

    m_clockTimer.setInterval(ClockNotifyIntervalMs);
    connect(&m_clockTimer, &QTimer::timeout, this, [this]() {
        if (m_stopwatchRunning) {
            emit elapsedMsChanged();
        }
    });
}

BoardModel *Engine::boardModel() const noexcept
{
    return m_boardModel;
}

int Engine::columns() const noexcept
{
    return Board::Columns;
}

int Engine::rows() const noexcept
{
    return Board::Rows;
}

int Engine::targetLines() const noexcept
{
    return SprintTargetLines;
}

Engine::State Engine::state() const noexcept
{
    return m_state;
}

Engine::Mode Engine::mode() const noexcept
{
    return m_mode;
}

int Engine::score() const noexcept
{
    return m_score;
}

int Engine::level() const noexcept
{
    return m_level;
}

int Engine::lines() const noexcept
{
    return m_lines;
}

int Engine::remainingLines() const noexcept
{
    if (m_mode != Mode::Sprint40) {
        return 0;
    }
    return std::max(0, SprintTargetLines - m_lines);
}

int Engine::elapsedMs() const noexcept
{
    if (!m_stopwatchRunning) {
        return m_accumulatedElapsedMs;
    }
    return m_accumulatedElapsedMs + static_cast<int>(m_stopwatch.elapsed());
}

int Engine::nextPiece() const noexcept
{
    if (m_bag.empty()) {
        return static_cast<int>(PieceType::None);
    }
    return static_cast<int>(m_bag.front());
}

int Engine::holdPiece() const noexcept
{
    return static_cast<int>(m_holdPiece);
}

bool Engine::canHold() const noexcept
{
    return m_canHold;
}

int Engine::combo() const noexcept
{
    return std::max(0, m_combo);
}

int Engine::pulseCharge() const noexcept
{
    return m_pulseCharge;
}

int Engine::pulseTarget() const noexcept
{
    return PulseChargeTarget;
}

bool Engine::pulseReady() const noexcept
{
    return m_pulseCharge >= PulseChargeTarget;
}

bool Engine::pulseAvailable() const noexcept
{
    return m_pulseAvailable;
}

/*!
    Starts a fresh round in \a mode, clearing the board, resetting stats and
    timers, and spawning the initial piece from a freshly shuffled 7-bag.
*/
void Engine::start(Mode mode)
{
    stopTimers();
    resetStopwatch();

    const int prevRemaining = remainingLines();
    const int prevLines = m_lines;
    const bool modeDidChange = (m_mode != mode);
    m_mode = mode;

    m_board.clear();
    m_bag.clear();
    m_pendingClearRows.clear();
    m_isPulseClear = false;
    m_remainingGravityMs = 0;
    m_remainingLockMs = 0;
    m_lockResets = 0;
    m_lowestPieceY = 0;

    setHoldPiece(PieceType::None);
    setCanHold(true);
    setScore(0);
    setLevel(1);
    m_lines = 0;
    setCombo(-1);
    setPulseCharge(0);

    if (modeDidChange) {
        emit modeChanged();
    }
    if (prevLines != 0) {
        emit linesChanged();
    }
    if (remainingLines() != prevRemaining) {
        emit remainingLinesChanged();
    }

    refillBag();

    const PieceType firstType = takeNextPiece();
    if (!spawnPieceType(firstType, false)) {
        m_state = State::Over;
        syncModel();
        emit stateChanged();
        emit ended(m_score, m_lines);
        return;
    }

    const bool stateWasPlaying = (m_state == State::Playing);
    m_state = State::Playing;
    syncModel();

    m_gravityTimer.start(gravityIntervalMs(m_level));
    startStopwatch();
    refreshLockTimer(false);

    if (!stateWasPlaying) {
        emit stateChanged();
    }
}

/*!
    Restarts the current round using the currently selected mode.
*/
void Engine::restart()
{
    start(m_mode);
}

/*!
    Aborts the current round, resets all board and session state, and returns
    the engine to State::Idle.
*/
void Engine::stop()
{
    stopTimers();
    resetStopwatch();

    const int prevNext = nextPiece();

    m_board.clear();
    m_bag.clear();
    m_pendingClearRows.clear();
    m_activePiece = PieceState{};
    m_isPulseClear = false;
    m_lockResets = 0;
    m_lowestPieceY = 0;
    m_remainingGravityMs = 0;
    m_remainingLockMs = 0;

    setHoldPiece(PieceType::None);
    setCanHold(true);
    setScore(0);
    setLevel(1);
    setLines(0);
    setCombo(-1);
    setPulseCharge(0);

    if (nextPiece() != prevNext) {
        emit nextPieceChanged();
    }

    const bool stateDidChange = (m_state != State::Idle);
    m_state = State::Idle;
    syncModel();

    if (stateDidChange) {
        emit stateChanged();
    }
}

/*!
    Toggles between active play (including an in-progress line clear) and State::Paused.
*/
void Engine::togglePause()
{
    if (m_state == State::Playing || m_state == State::LineClearing) {
        setPaused(true);
    } else if (m_state == State::Paused) {
        setPaused(false);
    }
}

/*!
    Pauses or resumes the active round while preserving remaining gravity, lock,
    and stopwatch durations.
*/
void Engine::setPaused(bool paused)
{
    if (paused) {
        if (m_state == State::LineClearing) {
            pauseStopwatch();
            finishLineClear(true);
            return;
        }
        if (m_state != State::Playing) {
            return;
        }

        m_remainingGravityMs = m_gravityTimer.isActive()
                                   ? std::max(1, m_gravityTimer.remainingTime())
                                   : gravityIntervalMs(m_level);
        m_remainingLockMs = m_lockTimer.isActive() ? std::max(1, m_lockTimer.remainingTime()) : 0;

        stopTimers();
        pauseStopwatch();
        m_state = State::Paused;
        updatePulseAvailability();
        emit stateChanged();
        return;
    }

    if (m_state != State::Paused) {
        return;
    }

    m_state = State::Playing;
    updatePulseAvailability();
    startStopwatch();

    const int gravityDelay =
        (m_remainingGravityMs > 0) ? m_remainingGravityMs : gravityIntervalMs(m_level);
    m_remainingGravityMs = 0;
    m_gravityTimer.start(gravityDelay);

    if (isGrounded()) {
        if (m_lockResets >= MaxLockResets) {
            m_remainingLockMs = 0;
            emit stateChanged();
            lockActivePiece(0, false);
            return;
        }
        const int lockDelay = (m_remainingLockMs > 0) ? m_remainingLockMs : LockDelayMs;
        m_remainingLockMs = 0;
        m_lockTimer.start(lockDelay);
    } else {
        m_remainingLockMs = 0;
    }

    emit stateChanged();
}

/*!
    Moves the active piece one column left if possible.
*/
bool Engine::moveLeft()
{
    if (m_state != State::Playing || !tryMove(-1, 0)) {
        return false;
    }
    const bool locked = refreshLockTimer(true);
    if (!locked) {
        syncModel();
        emit pieceMoved();
    }
    return true;
}

/*!
    Moves the active piece one column right if possible.
*/
bool Engine::moveRight()
{
    if (m_state != State::Playing || !tryMove(1, 0)) {
        return false;
    }
    const bool locked = refreshLockTimer(true);
    if (!locked) {
        syncModel();
        emit pieceMoved();
    }
    return true;
}

/*!
    Advances the active piece one row downward, awarding 1 point on success.
*/
bool Engine::softDrop()
{
    if (m_state != State::Playing) {
        return false;
    }
    if (!tryMove(0, 1)) {
        refreshLockTimer(false);
        return false;
    }

    setScore(m_score + 1);
    m_gravityTimer.start(gravityIntervalMs(m_level));
    const bool locked = refreshLockTimer(false);
    if (!locked) {
        syncModel();
    }
    return true;
}

/*!
    Instantly drops the active piece to its ghost landing row, awards 2 points
    per cell dropped, and locks it immediately.
*/
void Engine::hardDrop()
{
    if (m_state != State::Playing) {
        return;
    }

    const int targetY = m_board.ghostY(m_activePiece);
    const int distance = std::max(0, targetY - m_activePiece.y);
    m_activePiece.y = targetY;

    if (distance > 0) {
        setScore(m_score + distance * 2);
    }
    lockActivePiece(distance, true);
}

/*!
    Rotates the active piece 90 degrees clockwise using SRS wall kicks.
*/
bool Engine::rotateClockwise()
{
    return tryRotate(1);
}

/*!
    Rotates the active piece 90 degrees counter-clockwise using SRS wall kicks.
*/
bool Engine::rotateCounterClockwise()
{
    return tryRotate(-1);
}

/*!
    Swaps the active piece with the Hold slot (allowed once per locked piece).
*/
bool Engine::hold()
{
    if (m_state != State::Playing || !m_canHold) {
        return false;
    }

    const PieceType currentType = m_activePiece.type;
    const PieceType previousHold = m_holdPiece;

    setHoldPiece(currentType);
    setCanHold(false);

    const PieceType nextType = (previousHold == PieceType::None) ? takeNextPiece() : previousHold;

    if (!spawnPieceType(nextType, true)) {
        return false;
    }

    m_gravityTimer.start(gravityIntervalMs(m_level));
    const bool locked = refreshLockTimer(false);
    if (!locked) {
        syncModel();
        emit pieceMoved();
    }
    return true;
}

/*!
    Fires the Gravity Pulse when fully charged and the board contains at least
    one gap below a locked block. Collapses all floating blocks straight down
    and triggers cascade line clears (with bonus points) if any rows fill.
*/
bool Engine::triggerPulse()
{
    if (m_state != State::Playing || !pulseReady() || !m_board.canCascade()) {
        return false;
    }

    const int settledCells = m_board.applyGravityCascade();
    m_pulseCharge = 0;
    m_pulseAvailable = false;

    m_pendingClearRows = m_board.fullRows();
    if (!m_pendingClearRows.empty()) {
        m_isPulseClear = true;
        m_gravityTimer.stop();
        m_lockTimer.stop();

        const int cascadeCount = static_cast<int>(m_pendingClearRows.size());
        if (m_mode == Mode::Sprint40 && (m_lines + cascadeCount) >= SprintTargetLines) {
            pauseStopwatch();
        }

        m_state = State::LineClearing;
        syncModel();

        QVariantList rowList;
        rowList.reserve(static_cast<qsizetype>(m_pendingClearRows.size()));
        for (int row : m_pendingClearRows) {
            rowList.append(row);
        }

        const int nextCombo = m_combo + 1;
        setCombo(nextCombo);

        m_clearTimer.start(LineClearDelayMs);
        emit pulseChanged();
        emit stateChanged();
        emit pulseTriggered(settledCells, cascadeCount);
        emit linesCleared(cascadeCount, combo(), rowList);
        return true;
    }

    if (!resolveActivePieceOverlap()) {
        stopTimers();
        pauseStopwatch();
        m_state = State::Over;
        syncModel();
        emit pulseChanged();
        emit stateChanged();
        emit pulseTriggered(settledCells, 0);
        emit ended(m_score, m_lines);
        return true;
    }

    refreshLockTimer(false);
    syncModel();
    emit pulseChanged();
    emit pulseTriggered(settledCells, 0);
    return true;
}

/*!
    Seeds the internal 7-bag generator for deterministic testing.
*/
void Engine::setSeed(std::uint32_t seed)
{
    m_rng.seed(seed);
}

const Board &Engine::board() const noexcept
{
    return m_board;
}

PieceState Engine::activePiece() const noexcept
{
    return m_activePiece;
}

int Engine::gravityIntervalMs(int level) noexcept
{
    constexpr std::array<int, 15> Intervals = {800, 715, 635, 560, 490, 425, 365, 310,
                                               260, 215, 175, 140, 115, 95,  75};
    const int idx = std::clamp(level - 1, 0, static_cast<int>(Intervals.size()) - 1);
    return Intervals[static_cast<std::size_t>(idx)];
}

int Engine::lineClearPoints(int count, int level) noexcept
{
    if (count <= 0) {
        return 0;
    }
    switch (count) {
    case 1:
        return 100 * level;
    case 2:
        return 300 * level;
    case 3:
        return 500 * level;
    default:
        return (800 + (count - 4) * 300) * level;
    }
}

void Engine::setState(State newState)
{
    if (m_state == newState) {
        return;
    }
    m_state = newState;
    emit stateChanged();
}

void Engine::setScore(int newScore)
{
    if (m_score == newScore) {
        return;
    }
    m_score = newScore;
    emit scoreChanged();
}

void Engine::setLevel(int newLevel)
{
    if (m_level == newLevel) {
        return;
    }
    m_level = newLevel;
    emit levelChanged();
}

void Engine::setLines(int newLines)
{
    if (m_lines == newLines) {
        return;
    }
    const int prevRemaining = remainingLines();
    m_lines = newLines;
    emit linesChanged();
    if (remainingLines() != prevRemaining) {
        emit remainingLinesChanged();
    }
}

void Engine::setCombo(int newCombo)
{
    const int prevVisible = combo();
    m_combo = newCombo;
    if (combo() != prevVisible) {
        emit comboChanged();
    }
}

void Engine::setCanHold(bool allowed)
{
    if (m_canHold == allowed) {
        return;
    }
    m_canHold = allowed;
    emit canHoldChanged();
}

void Engine::setHoldPiece(PieceType piece)
{
    if (m_holdPiece == piece) {
        return;
    }
    m_holdPiece = piece;
    emit holdPieceChanged();
}

void Engine::setPulseCharge(int charge)
{
    const int clamped = std::clamp(charge, 0, PulseChargeTarget);
    const bool nextAvailable =
        (m_state == State::Playing) && (clamped >= PulseChargeTarget) && m_board.canCascade();
    if (m_pulseCharge == clamped && m_pulseAvailable == nextAvailable) {
        return;
    }
    m_pulseCharge = clamped;
    m_pulseAvailable = nextAvailable;
    emit pulseChanged();
}

void Engine::updatePulseAvailability()
{
    const bool nextAvailable = (m_state == State::Playing) && pulseReady() && m_board.canCascade();
    if (m_pulseAvailable == nextAvailable) {
        return;
    }
    m_pulseAvailable = nextAvailable;
    emit pulseChanged();
}

void Engine::refillBag()
{
    std::array<PieceType, PieceTypeCount> bag = {PieceType::I, PieceType::O, PieceType::T,
                                                 PieceType::S, PieceType::Z, PieceType::J,
                                                 PieceType::L};
    std::shuffle(bag.begin(), bag.end(), m_rng);
    for (PieceType piece : bag) {
        m_bag.push_back(piece);
    }
}

PieceType Engine::takeNextPiece()
{
    if (m_bag.size() < 2) {
        refillBag();
    }
    const PieceType next = m_bag.front();
    m_bag.pop_front();
    if (m_bag.front() != next) {
        emit nextPieceChanged();
    }
    return next;
}

bool Engine::spawnPieceType(PieceType type, bool emitTopOut)
{
    m_lockTimer.stop();
    m_lockResets = 0;
    m_activePiece = spawnPiece(type);
    m_lowestPieceY = m_activePiece.y;

    if (!m_board.canPlace(m_activePiece)) {
        stopTimers();
        pauseStopwatch();
        if (emitTopOut) {
            m_state = State::Over;
            updatePulseAvailability();
            syncModel();
            emit stateChanged();
            emit ended(m_score, m_lines);
        }
        return false;
    }
    return true;
}

bool Engine::resolveActivePieceOverlap()
{
    if (m_activePiece.type == PieceType::None || m_board.canPlace(m_activePiece)) {
        return true;
    }

    PieceState candidate = m_activePiece;
    while (candidate.y >= -2) {
        --candidate.y;
        if (m_board.canPlace(candidate)) {
            m_activePiece = candidate;
            m_lowestPieceY = m_activePiece.y;
            m_lockResets = 0;
            return true;
        }
    }
    return false;
}

bool Engine::tryMove(int dx, int dy)
{
    PieceState candidate = m_activePiece;
    candidate.x += dx;
    candidate.y += dy;
    if (!m_board.canPlace(candidate)) {
        return false;
    }

    m_activePiece = candidate;
    if (m_activePiece.y > m_lowestPieceY) {
        m_lowestPieceY = m_activePiece.y;
        m_lockResets = 0;
    }
    return true;
}

bool Engine::tryRotate(int delta)
{
    if (m_state != State::Playing || m_activePiece.type == PieceType::O) {
        return false;
    }

    const int fromRot = m_activePiece.rotation;
    const int toRot = normalizeRotation(fromRot + delta);
    const KickOffsets kicks = wallKicks(m_activePiece.type, fromRot, toRot);

    for (const CellOffset &offset : kicks) {
        PieceState candidate = m_activePiece;
        candidate.rotation = toRot;
        candidate.x += offset.x;
        candidate.y += offset.y;
        if (m_board.canPlace(candidate)) {
            m_activePiece = candidate;
            if (m_activePiece.y > m_lowestPieceY) {
                m_lowestPieceY = m_activePiece.y;
                m_lockResets = 0;
            }
            const bool locked = refreshLockTimer(true);
            if (!locked) {
                syncModel();
                emit pieceRotated();
            }
            return true;
        }
    }
    return false;
}

bool Engine::isGrounded() const
{
    PieceState below = m_activePiece;
    ++below.y;
    return !m_board.canPlace(below);
}

bool Engine::refreshLockTimer(bool isManipulation)
{
    if (!isGrounded()) {
        m_lockTimer.stop();
        return false;
    }

    if (m_lockResets >= MaxLockResets) {
        lockActivePiece(0, false);
        return true;
    }

    if (isManipulation) {
        ++m_lockResets;
        if (m_lockResets >= MaxLockResets) {
            lockActivePiece(0, false);
            return true;
        }
        m_lockTimer.start(LockDelayMs);
    } else if (!m_lockTimer.isActive()) {
        m_lockTimer.start(LockDelayMs);
    }
    return false;
}

void Engine::stepGravity()
{
    if (m_state != State::Playing) {
        return;
    }

    // Restore normal cadence after a partial post-pause gravity tick.
    const int targetInterval = gravityIntervalMs(m_level);
    if (m_gravityTimer.interval() != targetInterval) {
        m_gravityTimer.setInterval(targetInterval);
    }

    if (tryMove(0, 1)) {
        const bool locked = refreshLockTimer(false);
        if (!locked) {
            syncModel();
        }
        return;
    }

    refreshLockTimer(false);
}

void Engine::lockActivePiece(int dropDistance, bool hardDropped)
{
    m_lockTimer.stop();
    m_lockResets = 0;

    const bool insideBoard = m_board.lockPiece(m_activePiece);
    m_activePiece = PieceState{};

    if (!insideBoard) {
        stopTimers();
        pauseStopwatch();
        m_state = State::Over;
        updatePulseAvailability();
        syncModel();
        emit stateChanged();
        emit pieceLocked(dropDistance, hardDropped);
        emit ended(m_score, m_lines);
        return;
    }

    setCanHold(true);

    m_pendingClearRows = m_board.fullRows();
    if (!m_pendingClearRows.empty()) {
        m_isPulseClear = false;
        m_gravityTimer.stop();

        // Freeze Sprint40 stopwatch immediately so the clear animation does not pad winning time.
        const int pendingCount = static_cast<int>(m_pendingClearRows.size());
        if (m_mode == Mode::Sprint40 && (m_lines + pendingCount) >= SprintTargetLines) {
            pauseStopwatch();
        }

        m_state = State::LineClearing;
        updatePulseAvailability();
        syncModel();

        QVariantList rowList;
        rowList.reserve(static_cast<qsizetype>(m_pendingClearRows.size()));
        for (int row : m_pendingClearRows) {
            rowList.append(row);
        }

        const int nextCombo = m_combo + 1;
        setCombo(nextCombo);

        m_clearTimer.start(LineClearDelayMs);
        emit stateChanged();
        emit pieceLocked(dropDistance, hardDropped);
        emit linesCleared(pendingCount, combo(), rowList);
        return;
    }

    setCombo(-1);
    const PieceType nextType = takeNextPiece();
    if (!spawnPieceType(nextType, false)) {
        m_state = State::Over;
        updatePulseAvailability();
        syncModel();
        emit stateChanged();
        emit pieceLocked(dropDistance, hardDropped);
        emit ended(m_score, m_lines);
        return;
    }

    updatePulseAvailability();
    syncModel();
    m_gravityTimer.start(gravityIntervalMs(m_level));
    refreshLockTimer(false);
    emit pieceLocked(dropDistance, hardDropped);
}

void Engine::finishLineClear(bool pauseAfter)
{
    m_clearTimer.stop();
    if (m_state != State::LineClearing) {
        return;
    }

    const int prevCharge = m_pulseCharge;
    const bool prevAvailable = m_pulseAvailable;
    const bool wasPulseClear = m_isPulseClear;
    m_isPulseClear = false;

    const int clearedCount = m_board.clearRows(m_pendingClearRows);
    m_pendingClearRows.clear();

    auto emitPulseIfChanged = [this, prevCharge, prevAvailable]() {
        if (m_pulseCharge != prevCharge || m_pulseAvailable != prevAvailable) {
            emit pulseChanged();
        }
    };

    bool didLevelUp = false;
    if (clearedCount > 0) {
        const int basePoints = lineClearPoints(clearedCount, m_level);
        const int comboBonus = (m_combo > 0) ? (50 * m_combo * m_level) : 0;
        const int pulseBonus = wasPulseClear ? (150 * clearedCount * m_level) : 0;
        setScore(m_score + basePoints + comboBonus + pulseBonus);

        const int newTotalLines = m_lines + clearedCount;
        setLines(newTotalLines);

        if (!wasPulseClear) {
            m_pulseCharge = std::min(PulseChargeTarget, m_pulseCharge + clearedCount);
        }

        if (m_mode == Mode::Sprint40 && m_lines >= SprintTargetLines) {
            stopTimers();
            pauseStopwatch();
            m_state = State::Victory;
            m_pulseAvailable = false;
            syncModel();
            emitPulseIfChanged();
            emit stateChanged();
            emit won(elapsedMs(), m_score);
            return;
        }

        const int newLevel = (newTotalLines / LinesPerLevel) + 1;
        if (newLevel > m_level) {
            setLevel(newLevel);
            didLevelUp = true;
        }
    }

    // Preserve an in-flight piece across a Gravity Pulse cascade clear (lifting out of any
    // overlap).
    bool placementOk = true;
    if (m_activePiece.type == PieceType::None) {
        const PieceType nextType = takeNextPiece();
        placementOk = spawnPieceType(nextType, false);
    } else {
        placementOk = resolveActivePieceOverlap();
    }

    if (!placementOk) {
        stopTimers();
        pauseStopwatch();
        m_state = State::Over;
        m_pulseAvailable = false;
        syncModel();
        emitPulseIfChanged();
        emit stateChanged();
        if (didLevelUp) {
            emit levelUp(m_level);
        }
        emit ended(m_score, m_lines);
        return;
    }

    if (pauseAfter) {
        m_remainingGravityMs = gravityIntervalMs(m_level);
        m_remainingLockMs = 0;
        stopTimers();
        pauseStopwatch();
        m_state = State::Paused;
        m_pulseAvailable = false;
        syncModel();
        emitPulseIfChanged();
        emit stateChanged();
        if (didLevelUp) {
            emit levelUp(m_level);
        }
        return;
    }

    m_state = State::Playing;
    m_pulseAvailable = pulseReady() && m_board.canCascade();
    syncModel();
    m_gravityTimer.start(gravityIntervalMs(m_level));
    refreshLockTimer(false);
    emitPulseIfChanged();
    emit stateChanged();
    if (didLevelUp) {
        emit levelUp(m_level);
    }
}

void Engine::startStopwatch()
{
    if (m_stopwatchRunning) {
        return;
    }
    m_stopwatch.start();
    m_stopwatchRunning = true;
    m_clockTimer.start();
}

void Engine::pauseStopwatch()
{
    if (!m_stopwatchRunning) {
        return;
    }
    m_accumulatedElapsedMs += static_cast<int>(m_stopwatch.elapsed());
    m_stopwatchRunning = false;
    m_clockTimer.stop();
    emit elapsedMsChanged();
}

void Engine::resetStopwatch()
{
    const bool hadElapsed = (elapsedMs() != 0);
    m_accumulatedElapsedMs = 0;
    m_stopwatchRunning = false;
    m_clockTimer.stop();
    if (hadElapsed) {
        emit elapsedMsChanged();
    }
}

void Engine::syncModel()
{
    const bool showActive = (m_state == State::Playing || m_state == State::Paused) &&
                            m_activePiece.type != PieceType::None;
    const int ghost = showActive ? m_board.ghostY(m_activePiece) : 0;
    m_boardModel->sync(m_board, m_activePiece, ghost, showActive, m_pendingClearRows);
}

void Engine::stopTimers()
{
    m_gravityTimer.stop();
    m_lockTimer.stop();
    m_clearTimer.stop();
}

} // namespace KubeDrop
