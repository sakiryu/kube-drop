#include "Engine.h"

#include <QRandomGenerator>

#include <algorithm>
#include <array>
#include <utility>

namespace KubeDrop {

namespace {

constexpr int ClockNotifyIntervalMs = 50;
constexpr int SoftDropPoints = 1;
constexpr int HardDropPointsPerRow = 2;
constexpr int ExtraCascadeLinePoints = 300;
constexpr int ComboBonusPerLevel = 50;
constexpr int PulseBonusPerLine = 150;
constexpr int MaxOverlapLiftY = -2;

} // namespace

/*!
    \class KubeDrop::Engine
    \inmodule KubeDrop
    \inheaderfile Engine.h
    \brief Single QML-exposed controller driving the KubeDrop simulation loop.

    Engine coordinates the 7-bag piece generator, SRS rotation with wall kicks,
    lock delay, gravity timing, Hold/Next slots, Gravity Pulse cascades, scoring,
    and Endless/Sprint40 modes. QML interacts exclusively through its properties,
    invokable actions, and feedback signals.
*/

/*!
    \struct KubeDrop::Engine::Config
    \inmodule KubeDrop
    \inheaderfile Engine.h
    \brief Timing and progression parameters injected into \l {KubeDrop::Engine}.

    Default values match standard KubeDrop rules; unit tests override fields such as
    \c lockDelayMs, \c lineClearDelayMs, or \c sprintTargetLines for fast,
    deterministic runs. Out-of-range values are clamped automatically on construction.
*/

/*!
    \variable KubeDrop::Engine::Config::lockDelayMs
    \brief Duration in milliseconds a grounded piece waits before locking (default 400).
*/

/*!
    \variable KubeDrop::Engine::Config::lineClearDelayMs
    \brief Flash delay in milliseconds before completed rows collapse (default 220).
*/

/*!
    \variable KubeDrop::Engine::Config::sprintTargetLines
    \brief Number of cleared lines required to win Sprint40 mode (default 40).
*/

/*!
    \variable KubeDrop::Engine::Config::linesPerLevel
    \brief Number of cleared lines per speed level increase (default 10).
*/

/*!
    \variable KubeDrop::Engine::Config::pulseChargeTarget
    \brief Number of cleared lines required to charge Gravity Pulse (default 4).
*/

/*!
    \typedef KubeDrop::Engine::PieceGenerator
    \brief Callback returning the next \c PieceType to enqueue in place of the 7-bag randomizer.

    Pass a generator to \l setPieceGenerator() to drive deterministic piece sequences
    in tests, or pass an empty function to restore the standard shuffled 7-bag.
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

/*!
    \property KubeDrop::Engine::boardModel
    \brief The 200-cell QAbstractListModel exposed to QML for rendering the playfield.
*/

/*!
    \property KubeDrop::Engine::columns
    \brief Fixed column count of the playfield (10).
*/

/*!
    \property KubeDrop::Engine::rows
    \brief Fixed row count of the playfield (20).
*/

/*!
    \property KubeDrop::Engine::state
    \brief Current lifecycle state of the active round.
*/

/*!
    \property KubeDrop::Engine::mode
    \brief Active game mode (\c Endless or \c Sprint40).
*/

/*!
    \property KubeDrop::Engine::score
    \brief Current round score including drop, clear, combo, and Gravity Pulse bonuses.
*/

/*!
    \property KubeDrop::Engine::level
    \brief Current speed level, starting at 1 and advancing every \c linesPerLevel lines.
*/

/*!
    \property KubeDrop::Engine::lines
    \brief Total lines cleared during the current round.
*/

/*!
    \property KubeDrop::Engine::sprintTargetLines
    \brief Target line count required to win \c Sprint40 mode (default 40).
*/

/*!
    \property KubeDrop::Engine::elapsedMs
    \brief Active play duration in milliseconds (paused during \c State::Paused).
*/

/*!
    \property KubeDrop::Engine::nextPiece
    \brief Numeric PieceType identifier (\c 1..7, or \c 0 when idle) of the upcoming piece.
*/

/*!
    \property KubeDrop::Engine::holdPiece
    \brief Numeric PieceType identifier stored in the Hold slot (\c 0 when empty).
*/

/*!
    \property KubeDrop::Engine::canHold
    \brief Whether the Hold slot can still be used before the current piece locks.
*/

/*!
    \property KubeDrop::Engine::pulseCharge
    \brief Current Gravity Pulse meter charge from \c 0 up to \l pulseTarget.
*/

/*!
    \property KubeDrop::Engine::pulseTarget
    \brief Number of cleared lines required to fully charge Gravity Pulse (default 4).
*/

/*!
    \property KubeDrop::Engine::pulseReady
    \brief \c true when \l pulseCharge has reached \l pulseTarget.
*/

/*!
    \property KubeDrop::Engine::pulseAvailable
    \brief \c true when Gravity Pulse is fully charged, play is active, and at least one gap exists.
*/

/*!
    \fn void KubeDrop::Engine::pieceMoved()
    Emitted after the active piece moves horizontally or swaps via \l hold().
*/

/*!
    \fn void KubeDrop::Engine::pieceRotated()
    Emitted after the active piece rotates clockwise or counter-clockwise.
*/

/*!
    \fn void KubeDrop::Engine::pieceLocked(int dropDistance, bool hardDropped)
    Emitted when the active piece locks into the board after dropping \a dropDistance rows.
    \a hardDropped is \c true when triggered by \l hardDrop().
*/

/*!
    \fn void KubeDrop::Engine::pulseTriggered(int cascadeLines)
    Emitted when Gravity Pulse fires, reporting the number of complete rows (\a cascadeLines)
    formed by the cascade.
*/

/*!
    \fn void KubeDrop::Engine::linesCleared(int count, int combo, bool fromPulse)
    Emitted as \a count rows begin their clear flash at streak \a combo.
    \a fromPulse is \c true when triggered by a Gravity Pulse cascade.
*/

/*!
    \fn void KubeDrop::Engine::levelUp(int newLevel)
    Emitted when clearing lines advances the speed level to \a newLevel.
*/

/*!
    \fn void KubeDrop::Engine::ended(int finalScore, int totalLines)
    Emitted on top-out with the round's \a finalScore and \a totalLines cleared.
*/

/*!
    \fn void KubeDrop::Engine::won(int elapsedMs)
    Emitted on \c Sprint40 completion with the winning \a elapsedMs time.
*/

Engine::Engine(QObject *parent)
    : Engine(Config{}, parent)
{
}

Engine::Engine(const Config &config, QObject *parent)
    : QObject(parent)
    , m_config(sanitizeConfig(config))
    , m_boardModel(new BoardModel(this))
    , m_rng(QRandomGenerator::global()->generate())
{
    m_gravityTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_gravityTimer, &QTimer::timeout, this, &Engine::stepGravity);

    m_lockTimer.setSingleShot(true);
    m_lockTimer.setTimerType(Qt::PreciseTimer);
    m_lockTimer.setInterval(m_config.lockDelayMs);
    connect(&m_lockTimer, &QTimer::timeout, this, [this]() {
        if (m_state == State::Playing && isGrounded()) {
            lockActivePiece();
        }
    });

    m_clearTimer.setSingleShot(true);
    m_clearTimer.setTimerType(Qt::PreciseTimer);
    m_clearTimer.setInterval(m_config.lineClearDelayMs);
    connect(&m_clearTimer, &QTimer::timeout, this,
            [this]() { finishLineClear(AfterClear::Resume); });

    m_clockTimer.setInterval(ClockNotifyIntervalMs);
    connect(&m_clockTimer, &QTimer::timeout, this, &Engine::elapsedMsChanged);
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

int Engine::sprintTargetLines() const noexcept
{
    return m_config.sprintTargetLines;
}

int Engine::elapsedMs() const noexcept
{
    return m_stopwatch.isValid() ? m_accumulatedElapsedMs + static_cast<int>(m_stopwatch.elapsed())
                                 : m_accumulatedElapsedMs;
}

int Engine::nextPiece() const noexcept
{
    return pieceId(m_bag.empty() ? PieceType::None : m_bag.front());
}

int Engine::holdPiece() const noexcept
{
    return pieceId(m_holdPiece);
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
    return m_config.pulseChargeTarget;
}

bool Engine::pulseReady() const noexcept
{
    return m_pulseCharge >= m_config.pulseChargeTarget;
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
    const int prevNext = nextPiece();
    resetSession(mode);
    ensureBagReady();

    const PieceType initialPiece = popNextPiece();
    notifyNextPieceIfChanged(prevNext);

    if (!spawnPieceType(initialPiece)) {
        endWithTopOut();
        return;
    }

    const bool didStateChange = (m_state != State::Playing);
    m_state = State::Playing;
    syncModel();

    m_gravityTimer.start(gravityIntervalMs(m_level));
    startStopwatch();
    syncLockTimer();

    if (didStateChange) {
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
    const int prevNext = nextPiece();
    resetSession(m_mode);
    notifyNextPieceIfChanged(prevNext);

    const bool didStateChange = (m_state != State::Idle);
    m_state = State::Idle;
    syncModel();

    if (didStateChange) {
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
    Pauses (\a paused is \c true) or resumes (\a paused is \c false) the active
    round while preserving remaining gravity, lock, and stopwatch durations.
*/
void Engine::setPaused(bool paused)
{
    if (paused) {
        if (m_state == State::LineClearing) {
            pauseStopwatch();
            finishLineClear(AfterClear::Pause);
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

    const int remainingGravity = std::exchange(m_remainingGravityMs, 0);
    const int remainingLock = std::exchange(m_remainingLockMs, 0);
    const int gravityDelay =
        (remainingGravity > 0) ? remainingGravity : gravityIntervalMs(m_level);
    const int lockDelay = (remainingLock > 0) ? remainingLock : m_config.lockDelayMs;
    m_gravityTimer.start(gravityDelay);

    if (isGrounded()) {
        m_lockTimer.start(lockDelay);
    }

    emit stateChanged();
}

/*!
    Moves the active piece one column left if possible. Returns \c true on success.
*/
bool Engine::moveLeft()
{
    return moveHorizontal(-1);
}

/*!
    Moves the active piece one column right if possible. Returns \c true on success.
*/
bool Engine::moveRight()
{
    return moveHorizontal(1);
}

/*!
    Advances the active piece one row downward, awarding 1 point on success.
    Returns \c true if the piece moved down.
*/
bool Engine::softDrop()
{
    if (m_state != State::Playing) {
        return false;
    }
    if (!tryMove(0, 1)) {
        syncLockTimer();
        return false;
    }

    setProperty(m_score, m_score + SoftDropPoints, &Engine::scoreChanged);
    m_gravityTimer.start(gravityIntervalMs(m_level));
    syncLockTimer();
    syncModel();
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
        setProperty(m_score, m_score + distance * HardDropPointsPerRow, &Engine::scoreChanged);
    }
    lockActivePiece(distance, true);
}

/*!
    Rotates the active piece 90 degrees clockwise using SRS wall kicks.
    Returns \c true if the rotation succeeded.
*/
bool Engine::rotateClockwise()
{
    return tryRotate(1);
}

/*!
    Rotates the active piece 90 degrees counter-clockwise using SRS wall kicks.
    Returns \c true if the rotation succeeded.
*/
bool Engine::rotateCounterClockwise()
{
    return tryRotate(-1);
}

/*!
    Swaps the active piece with the Hold slot (allowed once per locked piece).
    Returns \c true if the swap succeeded.
*/
bool Engine::hold()
{
    if (m_state != State::Playing || !m_canHold) {
        return false;
    }

    const PieceType previousHold = m_holdPiece;
    setProperty(m_holdPiece, m_activePiece.type, &Engine::holdPieceChanged);
    setProperty(m_canHold, false, &Engine::canHoldChanged);

    const PieceType nextType = (previousHold == PieceType::None) ? takeNextPiece() : previousHold;
    if (!spawnPieceType(nextType)) {
        endWithTopOut();
        return false;
    }

    m_gravityTimer.start(gravityIntervalMs(m_level));
    syncLockTimer();
    syncModel();
    emit pieceMoved();
    return true;
}

/*!
    Fires the Gravity Pulse when fully charged and the board contains at least
    one gap below a locked block. Collapses all floating blocks straight down
    and triggers cascade line clears (with bonus points) if any rows fill.
    Returns \c true if the pulse fired.
*/
bool Engine::triggerPulse()
{
    if (!computePulseAvailable(m_pulseCharge)) {
        return false;
    }

    m_board.applyGravityCascade();
    m_pendingClearRows = m_board.fullRows();

    if (!m_pendingClearRows.empty()) {
        const int clearCount = beginLineClear(ClearSource::GravityPulse);
        emit stateChanged();
        emit pulseTriggered(clearCount);
        emit linesCleared(clearCount, combo(), true);
        return true;
    }

    if (!resolveActivePieceOverlap()) {
        setPulseCharge(0);
        if (haltRound(State::Over)) {
            emit stateChanged();
        }
        emit pulseTriggered(0);
        emit ended(m_score, m_lines);
        return true;
    }

    syncLockTimer();
    syncModel();
    setPulseCharge(0);
    emit pulseTriggered(0);
    return true;
}

/*!
    Seeds the internal 7-bag generator with \a seed for deterministic testing.
*/
void Engine::setSeed(std::uint32_t seed)
{
    m_rng.seed(seed);
}

/*!
    Overrides the default 7-bag generator with a custom \a generator callback
    (pass an empty function to restore standard 7-bag spawns).
*/
void Engine::setPieceGenerator(PieceGenerator generator)
{
    m_pieceGenerator = std::move(generator);
}

const Board &Engine::board() const noexcept
{
    return m_board;
}

PieceState Engine::activePiece() const noexcept
{
    return m_activePiece;
}

Engine::Config Engine::sanitizeConfig(Config config) noexcept
{
    config.lockDelayMs = std::max(0, config.lockDelayMs);
    config.lineClearDelayMs = std::max(0, config.lineClearDelayMs);
    config.sprintTargetLines = std::max(1, config.sprintTargetLines);
    config.linesPerLevel = std::max(1, config.linesPerLevel);
    config.pulseChargeTarget = std::max(1, config.pulseChargeTarget);
    return config;
}

int Engine::gravityIntervalMs(int level) noexcept
{
    constexpr int LevelCount = 15;
    constexpr std::array<int, LevelCount> Intervals = {800, 715, 635, 560, 490, 425, 365, 310,
                                                       260, 215, 175, 140, 115, 95,  75};
    const int idx = std::clamp(level - 1, 0, LevelCount - 1);
    return Intervals[idx];
}

int Engine::lineClearPoints(int count, int level) noexcept
{
    constexpr std::array<int, 4> BasePoints = {100, 300, 500, 800};
    if (count <= 0) {
        return 0;
    }
    const int base = (count <= 4) ? BasePoints[count - 1]
                                  : (BasePoints.back() + (count - 4) * ExtraCascadeLinePoints);
    return base * level;
}

bool Engine::computePulseAvailable(int charge) const
{
    return (m_state == State::Playing) && (charge >= m_config.pulseChargeTarget) &&
           m_board.canCascade();
}

void Engine::setPulseCharge(int charge)
{
    const int clamped = std::clamp(charge, 0, m_config.pulseChargeTarget);
    const bool nextAvailable = computePulseAvailable(clamped);
    if (m_pulseCharge == clamped && m_pulseAvailable == nextAvailable) {
        return;
    }
    m_pulseCharge = clamped;
    m_pulseAvailable = nextAvailable;
    emit pulseChanged();
}

void Engine::updatePulseAvailability()
{
    setPulseCharge(m_pulseCharge);
}

void Engine::notifyNextPieceIfChanged(int prevNext)
{
    if (nextPiece() != prevNext) {
        emit nextPieceChanged();
    }
}

void Engine::resetSession(Mode newMode)
{
    stopTimers();
    resetStopwatch();

    m_board.clear();
    m_bag.clear();
    m_pendingClearRows.clear();
    m_activePiece = PieceState{};
    m_clearSource = ClearSource::PieceLock;
    m_remainingGravityMs = 0;
    m_remainingLockMs = 0;
    m_lockResets = 0;
    m_lowestPieceY = 0;
    m_combo = -1;

    setProperty(m_mode, newMode, &Engine::modeChanged);
    setProperty(m_holdPiece, PieceType::None, &Engine::holdPieceChanged);
    setProperty(m_canHold, true, &Engine::canHoldChanged);
    setProperty(m_score, 0, &Engine::scoreChanged);
    setProperty(m_level, 1, &Engine::levelChanged);
    setProperty(m_lines, 0, &Engine::linesChanged);
    setPulseCharge(0);
}

bool Engine::haltRound(State finalState)
{
    stopTimers();
    pauseStopwatch();
    const bool didStateChange = (m_state != finalState);
    m_state = finalState;
    updatePulseAvailability();
    syncModel();
    return didStateChange;
}

void Engine::endWithTopOut()
{
    if (haltRound(State::Over)) {
        emit stateChanged();
    }
    emit ended(m_score, m_lines);
}

void Engine::ensureBagReady()
{
    constexpr std::size_t MinBufferedPieces = 2; // current spawn + visible NEXT preview
    if (m_pieceGenerator) {
        while (m_bag.size() < MinBufferedPieces) {
            m_bag.push_back(m_pieceGenerator());
        }
        return;
    }
    if (m_bag.size() < MinBufferedPieces) {
        refillBag();
    }
}

void Engine::refillBag()
{
    auto bag = AllPieceTypes;
    std::ranges::shuffle(bag, m_rng);
    m_bag.insert(m_bag.end(), bag.begin(), bag.end());
}

PieceType Engine::popNextPiece()
{
    ensureBagReady();
    const PieceType next = m_bag.front();
    m_bag.pop_front();
    ensureBagReady();
    return next;
}

PieceType Engine::takeNextPiece()
{
    const int prevNext = nextPiece();
    const PieceType next = popNextPiece();
    notifyNextPieceIfChanged(prevNext);
    return next;
}

bool Engine::spawnPieceType(PieceType type)
{
    m_lockTimer.stop();
    m_lockResets = 0;
    m_activePiece = spawnPiece(type);
    m_lowestPieceY = m_activePiece.y;
    return m_board.canPlace(m_activePiece);
}

void Engine::applyActivePiece(const PieceState &candidate)
{
    m_activePiece = candidate;
    if (m_activePiece.y > m_lowestPieceY) {
        m_lowestPieceY = m_activePiece.y;
        m_lockResets = 0;
    }
}

bool Engine::resolveActivePieceOverlap()
{
    if (m_activePiece.type == PieceType::None || m_board.canPlace(m_activePiece)) {
        return true;
    }

    PieceState candidate = m_activePiece;
    while (candidate.y > MaxOverlapLiftY) {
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

bool Engine::moveHorizontal(int dx)
{
    if (m_state != State::Playing || !tryMove(dx, 0)) {
        return false;
    }
    if (!handleGroundedManipulation()) {
        syncModel();
        emit pieceMoved();
    }
    return true;
}

bool Engine::tryMove(int dx, int dy)
{
    PieceState candidate = m_activePiece;
    candidate.x += dx;
    candidate.y += dy;
    if (!m_board.canPlace(candidate)) {
        return false;
    }

    applyActivePiece(candidate);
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

    for (const KickDelta &kick : kicks) {
        PieceState candidate = m_activePiece;
        candidate.rotation = toRot;
        candidate.x += kick.dx;
        candidate.y += kick.dy;
        if (m_board.canPlace(candidate)) {
            applyActivePiece(candidate);
            if (!handleGroundedManipulation()) {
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

void Engine::syncLockTimer()
{
    if (!isGrounded()) {
        m_lockTimer.stop();
        return;
    }
    if (!m_lockTimer.isActive()) {
        m_lockTimer.start(m_config.lockDelayMs);
    }
}

bool Engine::handleGroundedManipulation()
{
    if (!isGrounded()) {
        m_lockTimer.stop();
        return false;
    }

    ++m_lockResets;
    if (m_lockResets >= MaxLockResets) {
        lockActivePiece();
        return true;
    }
    m_lockTimer.start(m_config.lockDelayMs);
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

    const bool moved = tryMove(0, 1);
    syncLockTimer();
    if (moved) {
        syncModel();
    }
}

void Engine::lockActivePiece(int dropDistance, bool hardDropped)
{
    m_lockTimer.stop();
    m_lockResets = 0;

    const bool insideBoard = m_board.lockPiece(m_activePiece);
    m_activePiece = PieceState{};

    if (!insideBoard) {
        if (haltRound(State::Over)) {
            emit stateChanged();
        }
        emit pieceLocked(dropDistance, hardDropped);
        emit ended(m_score, m_lines);
        return;
    }

    setProperty(m_canHold, true, &Engine::canHoldChanged);

    m_pendingClearRows = m_board.fullRows();
    if (!m_pendingClearRows.empty()) {
        const int clearCount = beginLineClear(ClearSource::PieceLock);
        emit stateChanged();
        emit pieceLocked(dropDistance, hardDropped);
        emit linesCleared(clearCount, combo(), false);
        return;
    }

    m_combo = -1;
    if (!spawnPieceType(takeNextPiece())) {
        if (haltRound(State::Over)) {
            emit stateChanged();
        }
        emit pieceLocked(dropDistance, hardDropped);
        emit ended(m_score, m_lines);
        return;
    }

    updatePulseAvailability();
    syncModel();
    m_gravityTimer.start(gravityIntervalMs(m_level));
    syncLockTimer();
    emit pieceLocked(dropDistance, hardDropped);
}

int Engine::beginLineClear(ClearSource source)
{
    m_clearSource = source;
    m_gravityTimer.stop();
    m_lockTimer.stop();

    // Freeze Sprint40 stopwatch immediately so the clear animation does not pad winning time.
    const int pendingCount = static_cast<int>(m_pendingClearRows.size());
    if (m_mode == Mode::Sprint40 && (m_lines + pendingCount) >= m_config.sprintTargetLines) {
        pauseStopwatch();
    }

    m_state = State::LineClearing;
    if (source == ClearSource::GravityPulse) {
        setPulseCharge(0);
    } else {
        updatePulseAvailability();
    }
    syncModel();

    ++m_combo;
    m_clearTimer.start(m_config.lineClearDelayMs);
    return pendingCount;
}

Engine::ClearOutcome Engine::applyClearRewards(int clearedCount, ClearSource source)
{
    ClearOutcome outcome;
    outcome.nextPulseCharge = m_pulseCharge;

    if (clearedCount <= 0) {
        return outcome;
    }

    const bool fromPulse = (source == ClearSource::GravityPulse);
    const int basePoints = lineClearPoints(clearedCount, m_level);
    const int comboBonus = (m_combo > 0) ? (ComboBonusPerLevel * m_combo * m_level) : 0;
    const int pulseBonus = fromPulse ? (PulseBonusPerLine * clearedCount * m_level) : 0;
    setProperty(m_score, m_score + basePoints + comboBonus + pulseBonus, &Engine::scoreChanged);

    const int newTotalLines = m_lines + clearedCount;
    setProperty(m_lines, newTotalLines, &Engine::linesChanged);

    if (!fromPulse) {
        outcome.nextPulseCharge = std::min(m_config.pulseChargeTarget, m_pulseCharge + clearedCount);
    }

    if (m_mode == Mode::Sprint40 && m_lines >= m_config.sprintTargetLines) {
        outcome.nextState = State::Victory;
    } else {
        const int newLevel = (newTotalLines / m_config.linesPerLevel) + 1;
        if (newLevel > m_level) {
            setProperty(m_level, newLevel, &Engine::levelChanged);
            outcome.didLevelUp = true;
        }
    }

    return outcome;
}

void Engine::finishLineClear(AfterClear afterClear)
{
    m_clearTimer.stop();
    if (m_state != State::LineClearing) {
        return;
    }

    const ClearSource clearSource = std::exchange(m_clearSource, ClearSource::PieceLock);
    const int clearedCount = m_board.clearRows(m_pendingClearRows);
    m_pendingClearRows.clear();

    ClearOutcome outcome = applyClearRewards(clearedCount, clearSource);

    if (outcome.nextState == State::Playing) {
        // Preserve an in-flight piece across a Gravity Pulse cascade clear.
        const bool placementOk = (m_activePiece.type == PieceType::None)
                                     ? spawnPieceType(takeNextPiece())
                                     : resolveActivePieceOverlap();
        if (!placementOk) {
            outcome.nextState = State::Over;
        } else if (afterClear == AfterClear::Pause) {
            outcome.nextState = State::Paused;
        }
    }

    if (outcome.nextState == State::Playing) {
        m_state = State::Playing;
        syncModel();
        m_gravityTimer.start(gravityIntervalMs(m_level));
        syncLockTimer();
    } else {
        if (outcome.nextState == State::Paused) {
            m_remainingGravityMs = gravityIntervalMs(m_level);
            m_remainingLockMs = 0;
        }
        haltRound(outcome.nextState);
    }

    setPulseCharge(outcome.nextPulseCharge);
    emit stateChanged();
    if (outcome.didLevelUp) {
        emit levelUp(m_level);
    }
    if (outcome.nextState == State::Victory) {
        emit won(elapsedMs());
    } else if (outcome.nextState == State::Over) {
        emit ended(m_score, m_lines);
    }
}

void Engine::startStopwatch()
{
    if (m_stopwatch.isValid()) {
        return;
    }
    m_stopwatch.start();
    // Only poll elapsedMsChanged while the Sprint 40L HUD stopwatch is displayed.
    if (m_mode == Mode::Sprint40) {
        m_clockTimer.start();
    }
}

void Engine::pauseStopwatch()
{
    if (!m_stopwatch.isValid()) {
        return;
    }
    m_accumulatedElapsedMs = elapsedMs();
    m_stopwatch.invalidate();
    m_clockTimer.stop();
    emit elapsedMsChanged();
}

void Engine::resetStopwatch()
{
    const bool hadElapsed = (elapsedMs() != 0);
    m_accumulatedElapsedMs = 0;
    m_stopwatch.invalidate();
    m_clockTimer.stop();
    if (hadElapsed) {
        emit elapsedMsChanged();
    }
}

void Engine::syncModel()
{
    const bool showActive = (m_state == State::Playing || m_state == State::Paused);
    m_boardModel->sync(m_board, showActive ? m_activePiece : PieceState{}, m_pendingClearRows);
}

void Engine::stopTimers()
{
    m_gravityTimer.stop();
    m_lockTimer.stop();
    m_clearTimer.stop();
}

} // namespace KubeDrop
