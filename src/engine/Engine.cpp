#include "Engine.h"

#include <algorithm>
#include <array>

namespace KubeDrop {

namespace {

constexpr int kClockIntervalMs = 100;

} // namespace

Engine::Engine(QObject *parent) : QObject(parent), m_boardModel(this), m_rng(std::random_device{}())
{
    m_gravityTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_gravityTimer, &QTimer::timeout, this, &Engine::stepGravity);

    m_lockTimer.setSingleShot(true);
    m_lockTimer.setInterval(kLockDelayMs);
    connect(&m_lockTimer, &QTimer::timeout, this, [this]() {
        if (m_state == State::Playing && isGrounded()) {
            lockActivePiece(0, false);
        }
    });

    m_clearTimer.setSingleShot(true);
    m_clearTimer.setInterval(kLineClearDelayMs);
    connect(&m_clearTimer, &QTimer::timeout, this, &Engine::finishLineClear);

    m_clockTimer.setInterval(kClockIntervalMs);
    connect(&m_clockTimer, &QTimer::timeout, this, [this]() {
        if (m_state == State::Playing || m_state == State::LineClearing) {
            m_elapsedMs += kClockIntervalMs;
            emit elapsedMsChanged();
        }
    });
}

BoardModel *Engine::boardModel()
{
    return &m_boardModel;
}

int Engine::columns() const noexcept
{
    return Board::kColumns;
}

int Engine::rows() const noexcept
{
    return Board::kRows;
}

int Engine::targetLines() const noexcept
{
    return kSprintTargetLines;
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
    return std::max(0, kSprintTargetLines - m_lines);
}

int Engine::elapsedMs() const noexcept
{
    return m_elapsedMs;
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

void Engine::start(Mode mode)
{
    stopTimers();

    if (m_mode != mode) {
        m_mode = mode;
        emit modeChanged();
    }

    m_board.clear();
    m_bag.clear();
    m_pendingClearRows.clear();

    m_holdPiece = PieceType::None;
    emit holdPieceChanged();
    setCanHold(true);

    setScore(0);
    setLevel(1);
    setLines(0);
    setCombo(-1);

    if (m_elapsedMs != 0) {
        m_elapsedMs = 0;
        emit elapsedMsChanged();
    }

    refillBag();
    setState(State::Playing);

    if (spawnNextPiece()) {
        m_gravityTimer.start(gravityIntervalMs(m_level));
        m_clockTimer.start();
    }
}

void Engine::restart()
{
    start(m_mode);
}

void Engine::stop()
{
    stopTimers();
    m_board.clear();
    m_bag.clear();
    m_pendingClearRows.clear();
    m_activePiece = PieceState{};
    m_holdPiece = PieceType::None;
    emit holdPieceChanged();
    emit nextPieceChanged();
    setCanHold(true);
    setState(State::Idle);
    syncModel();
}

void Engine::togglePause()
{
    if (m_state == State::Playing) {
        setPaused(true);
    } else if (m_state == State::Paused) {
        setPaused(false);
    }
}

void Engine::setPaused(bool paused)
{
    if (paused) {
        if (m_state == State::LineClearing) {
            finishLineClear();
        }
        if (m_state != State::Playing) {
            return;
        }
        stopTimers();
        setState(State::Paused);
        return;
    }

    if (m_state != State::Paused) {
        return;
    }
    setState(State::Playing);
    m_gravityTimer.start(gravityIntervalMs(m_level));
    m_clockTimer.start();
    refreshLockTimer(false);
}

bool Engine::moveLeft()
{
    if (m_state != State::Playing || !tryMove(-1, 0)) {
        return false;
    }
    refreshLockTimer(true);
    syncModel();
    emit pieceMoved();
    return true;
}

bool Engine::moveRight()
{
    if (m_state != State::Playing || !tryMove(1, 0)) {
        return false;
    }
    refreshLockTimer(true);
    syncModel();
    emit pieceMoved();
    return true;
}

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
    refreshLockTimer(false);
    syncModel();
    return true;
}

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

bool Engine::rotateClockwise()
{
    return tryRotate(1);
}

bool Engine::rotateCounterClockwise()
{
    return tryRotate(-1);
}

bool Engine::hold()
{
    if (m_state != State::Playing || !m_canHold) {
        return false;
    }

    m_lockTimer.stop();
    m_lockResets = 0;

    const PieceType currentType = m_activePiece.type;
    const PieceType previousHold = m_holdPiece;
    m_holdPiece = currentType;
    emit holdPieceChanged();
    setCanHold(false);

    if (previousHold == PieceType::None) {
        return spawnNextPiece();
    }

    m_activePiece = spawnPiece(previousHold);
    if (!m_board.canPlace(m_activePiece)) {
        stopTimers();
        setState(State::Over);
        syncModel();
        emit ended(m_score, m_lines);
        return false;
    }

    m_gravityTimer.start(gravityIntervalMs(m_level));
    refreshLockTimer(false);
    syncModel();
    emit pieceMoved();
    return true;
}

void Engine::setSeed(std::uint32_t seed)
{
    m_rng.seed(seed);
}

void Engine::stepGravity()
{
    if (m_state != State::Playing) {
        return;
    }
    if (tryMove(0, 1)) {
        refreshLockTimer(false);
        syncModel();
        return;
    }
    if (!m_lockTimer.isActive()) {
        m_lockTimer.start();
    }
}

void Engine::completePendingLineClear()
{
    if (m_state == State::LineClearing) {
        m_clearTimer.stop();
        finishLineClear();
    }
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
    // Smooth speed curve from 800 ms (level 1) down to 75 ms (level 15+).
    constexpr std::array<int, 15> kIntervals = {800, 715, 635, 560, 490, 425, 365, 310,
                                                260, 215, 175, 140, 115, 95,  75};
    const int idx = std::clamp(level - 1, 0, static_cast<int>(kIntervals.size()) - 1);
    return kIntervals[static_cast<std::size_t>(idx)];
}

int Engine::lineClearPoints(int count, int level) noexcept
{
    switch (count) {
    case 1:
        return 100 * level;
    case 2:
        return 300 * level;
    case 3:
        return 500 * level;
    case 4:
        return 800 * level;
    default:
        return 0;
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
    m_lines = newLines;
    emit linesChanged();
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

void Engine::refillBag()
{
    std::array<PieceType, kPieceTypeCount> bag = {PieceType::I, PieceType::O, PieceType::T,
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
    if (m_bag.empty()) {
        refillBag();
    }
    emit nextPieceChanged();
    return next;
}

bool Engine::spawnNextPiece()
{
    m_lockTimer.stop();
    m_lockResets = 0;
    m_activePiece = spawnPiece(takeNextPiece());

    if (!m_board.canPlace(m_activePiece)) {
        stopTimers();
        setState(State::Over);
        syncModel();
        emit ended(m_score, m_lines);
        return false;
    }

    refreshLockTimer(false);
    syncModel();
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
    m_activePiece = candidate;
    return true;
}

bool Engine::tryRotate(int delta)
{
    if (m_state != State::Playing) {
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
            refreshLockTimer(true);
            syncModel();
            emit pieceRotated();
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

void Engine::refreshLockTimer(bool resetGrace)
{
    if (!isGrounded()) {
        m_lockTimer.stop();
        return;
    }

    if (!m_lockTimer.isActive()) {
        m_lockTimer.start();
    } else if (resetGrace && m_lockResets < kMaxLockResets) {
        ++m_lockResets;
        m_lockTimer.start();
    }
}

void Engine::lockActivePiece(int dropDistance, bool hardDropped)
{
    m_lockTimer.stop();
    m_lockResets = 0;

    const bool insideBoard = m_board.lockPiece(m_activePiece);
    m_activePiece = PieceState{};
    setCanHold(true);

    emit pieceLocked(dropDistance, hardDropped);

    if (!insideBoard) {
        stopTimers();
        setState(State::Over);
        syncModel();
        emit ended(m_score, m_lines);
        return;
    }

    m_pendingClearRows = m_board.fullRows();
    if (!m_pendingClearRows.empty()) {
        m_gravityTimer.stop();
        setState(State::LineClearing);
        syncModel();

        QVariantList rowList;
        rowList.reserve(static_cast<qsizetype>(m_pendingClearRows.size()));
        for (int row : m_pendingClearRows) {
            rowList.append(row);
        }

        const int nextCombo = m_combo + 1;
        setCombo(nextCombo);
        emit linesCleared(static_cast<int>(m_pendingClearRows.size()), combo(), rowList);

        m_clearTimer.start();
        return;
    }

    setCombo(-1);
    if (spawnNextPiece()) {
        m_gravityTimer.start(gravityIntervalMs(m_level));
    }
}

void Engine::finishLineClear()
{
    if (m_state != State::LineClearing) {
        return;
    }

    const int clearedCount = m_board.clearRows(m_pendingClearRows);
    m_pendingClearRows.clear();

    if (clearedCount > 0) {
        const int basePoints = lineClearPoints(clearedCount, m_level);
        const int comboBonus = (m_combo > 0) ? (50 * m_combo * m_level) : 0;
        setScore(m_score + basePoints + comboBonus);

        const int newTotalLines = m_lines + clearedCount;
        setLines(newTotalLines);

        const int newLevel = (newTotalLines / kLinesPerLevel) + 1;
        if (newLevel > m_level) {
            setLevel(newLevel);
            emit levelUp(m_level);
        }

        if (m_mode == Mode::Sprint40 && m_lines >= kSprintTargetLines) {
            stopTimers();
            setState(State::Victory);
            syncModel();
            emit won(m_elapsedMs, m_score);
            return;
        }
    }

    setState(State::Playing);
    if (spawnNextPiece()) {
        m_gravityTimer.start(gravityIntervalMs(m_level));
    }
}

void Engine::syncModel()
{
    const bool showActive = (m_state == State::Playing || m_state == State::Paused) &&
                            m_activePiece.type != PieceType::None;
    const int ghost = showActive ? m_board.ghostY(m_activePiece) : 0;
    m_boardModel.sync(m_board, m_activePiece, ghost, showActive, m_pendingClearRows);
}

void Engine::stopTimers()
{
    m_gravityTimer.stop();
    m_lockTimer.stop();
    m_clearTimer.stop();
    m_clockTimer.stop();
}

} // namespace KubeDrop
