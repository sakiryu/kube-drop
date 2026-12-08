import QtQuick
import KubeDrop

// Desktop keyboard input controller with dedicated DAS/ARR movement repeat.
Item {
    id: root

    required property Engine engine

    signal menuRequested
    signal soundToggled

    readonly property int dasMs: 150
    readonly property int arrMs: 45
    readonly property int softDropRepeatMs: 45

    property int endInputLockoutMs: 450
    property bool endInputLocked: false

    property bool leftArrowHeld: false
    property bool aKeyHeld: false
    property bool rightArrowHeld: false
    property bool dKeyHeld: false
    property bool downArrowHeld: false
    property bool sKeyHeld: false

    readonly property bool leftHeld: leftArrowHeld || aKeyHeld
    readonly property bool rightHeld: rightArrowHeld || dKeyHeld
    readonly property bool downHeld: downArrowHeld || sKeyHeld
    property int horizontalDir: 0

    onVisibleChanged: {
        if (!visible) {
            resetInputState()
            clearEndInputLockout()
        }
    }

    onEnabledChanged: {
        if (!enabled) {
            resetInputState()
        }
    }

    function pauseTimers(): void {
        horizontalTimer.stop()
        softDropTimer.stop()
    }

    function clearEndInputLockout(): void {
        endInputLockoutTimer.stop()
        endInputLocked = false
    }

    function resetInputState(): void {
        leftArrowHeld = false
        aKeyHeld = false
        rightArrowHeld = false
        dKeyHeld = false
        downArrowHeld = false
        sKeyHeld = false
        horizontalDir = 0
        pauseTimers()
    }

    function stepHorizontal(): void {
        if (horizontalDir < 0) {
            root.engine.moveLeft()
        } else if (horizontalDir > 0) {
            root.engine.moveRight()
        }
    }

    function startHorizontalHold(dir: int): void {
        horizontalDir = dir
        stepHorizontal()
        if (root.engine.state === Engine.Playing) {
            horizontalTimer.stop()
            horizontalTimer.repeat = false
            horizontalTimer.interval = dasMs
            horizontalTimer.start()
        }
    }

    function updateHorizontalRelease(): void {
        const prevDir = horizontalDir
        if (leftHeld && !rightHeld) {
            horizontalDir = -1
        } else if (rightHeld && !leftHeld) {
            horizontalDir = 1
        } else {
            horizontalDir = 0
            horizontalTimer.stop()
            return
        }
        if (horizontalDir !== prevDir && root.engine.state === Engine.Playing) {
            startHorizontalHold(horizontalDir)
        }
    }

    function resumeHeldInputs(): void {
        if (horizontalDir !== 0) {
            startHorizontalHold(horizontalDir)
        }
        if (downHeld && root.engine.state === Engine.Playing) {
            root.engine.softDrop()
            softDropTimer.restart()
        }
    }

    function handleStateKey(state: int, key: int): bool {
        if (key === Qt.Key_M) {
            root.soundToggled()
            return true
        }

        const isConfirm = key === Qt.Key_Return
            || key === Qt.Key_Enter
            || key === Qt.Key_Space

        if (state === Engine.Paused) {
            if (isConfirm || key === Qt.Key_P || key === Qt.Key_Escape) {
                root.engine.setPaused(false)
                return true
            }
            if (key === Qt.Key_R) {
                root.engine.restart()
                return true
            }
            return false
        }

        if (state === Engine.Over || state === Engine.Victory) {
            if (key === Qt.Key_R) {
                root.engine.restart()
                return true
            }
            if (isConfirm || key === Qt.Key_Escape) {
                if (root.endInputLocked) {
                    return true
                }
                if (isConfirm) {
                    root.engine.restart()
                } else {
                    root.menuRequested()
                }
                return true
            }
            return false
        }

        if ((state === Engine.Playing || state === Engine.LineClearing)
                && (key === Qt.Key_P || key === Qt.Key_Escape)) {
            root.engine.setPaused(true)
            return true
        }

        return false
    }

    Timer {
        id: endInputLockoutTimer

        interval: Math.max(0, root.endInputLockoutMs)
        repeat: false
        onTriggered: root.endInputLocked = false
    }

    Timer {
        id: horizontalTimer

        repeat: false
        onTriggered: {
            if (root.engine.state !== Engine.Playing || root.horizontalDir === 0) {
                horizontalTimer.stop()
                return
            }
            root.stepHorizontal()
            if (root.engine.state !== Engine.Playing || root.horizontalDir === 0) {
                horizontalTimer.stop()
                return
            }
            // Transition from the one-shot DAS delay into repeating ARR.
            if (!horizontalTimer.repeat) {
                horizontalTimer.interval = root.arrMs
                horizontalTimer.repeat = true
                horizontalTimer.start()
            }
        }
    }

    Timer {
        id: softDropTimer

        interval: root.softDropRepeatMs
        repeat: true
        onTriggered: {
            if (root.engine.state !== Engine.Playing || !root.downHeld) {
                softDropTimer.stop()
                return
            }
            root.engine.softDrop()
        }
    }

    Connections {
        target: root.engine

        function onStateChanged(): void {
            if (root.engine.state === Engine.LineClearing) {
                root.clearEndInputLockout()
                root.pauseTimers()
            } else if (root.engine.state === Engine.Playing) {
                root.clearEndInputLockout()
                root.resumeHeldInputs()
            } else {
                root.resetInputState()
                if (root.engine.state === Engine.Over || root.engine.state === Engine.Victory) {
                    if (root.endInputLockoutMs > 0) {
                        root.endInputLocked = true
                        endInputLockoutTimer.restart()
                    } else {
                        root.clearEndInputLockout()
                    }
                } else {
                    root.clearEndInputLockout()
                }
            }
        }
    }

    Connections {
        target: root.Window.window

        function onActiveChanged(): void {
            if (root.Window.window && !root.Window.window.active) {
                root.resetInputState()
            }
        }
    }

    Connections {
        target: Application

        function onStateChanged(): void {
            if (Application.state !== Qt.ApplicationActive) {
                root.resetInputState()
            }
        }
    }

    Keys.onPressed: event => {
        // Leave Ctrl/Alt system & Felgo resolution shortcuts (e.g. Ctrl+1..8, Ctrl+Q) untouched.
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier)) {
            return
        }
        if (event.isAutoRepeat) {
            event.accepted = true
            return
        }

        if (handleStateKey(root.engine.state, event.key)) {
            event.accepted = true
            return
        }

        if (root.engine.state !== Engine.Playing) {
            return
        }

        // Movement keys driven by arcade DAS/ARR timers (independent of OS key repeat)
        switch (event.key) {
        case Qt.Key_Left:
        case Qt.Key_A: {
            const wasLeft = leftHeld
            if (event.key === Qt.Key_Left) {
                leftArrowHeld = true
            } else {
                aKeyHeld = true
            }
            if (!wasLeft || horizontalDir !== -1) {
                startHorizontalHold(-1)
            }
            break
        }
        case Qt.Key_Right:
        case Qt.Key_D: {
            const wasRight = rightHeld
            if (event.key === Qt.Key_Right) {
                rightArrowHeld = true
            } else {
                dKeyHeld = true
            }
            if (!wasRight || horizontalDir !== 1) {
                startHorizontalHold(1)
            }
            break
        }
        case Qt.Key_Down:
        case Qt.Key_S: {
            const wasDown = downHeld
            if (event.key === Qt.Key_Down) {
                downArrowHeld = true
            } else {
                sKeyHeld = true
            }
            if (!wasDown) {
                root.engine.softDrop()
                softDropTimer.restart()
            }
            break
        }
        case Qt.Key_Up:
        case Qt.Key_W:
        case Qt.Key_X:
            root.engine.rotateClockwise()
            break
        case Qt.Key_Z:
            root.engine.rotateCounterClockwise()
            break
        case Qt.Key_Space:
            root.engine.hardDrop()
            break
        case Qt.Key_C:
        case Qt.Key_Shift:
            root.engine.hold()
            break
        case Qt.Key_E:
        case Qt.Key_Return:
        case Qt.Key_Enter:
            root.engine.triggerPulse()
            break
        default:
            return
        }
        event.accepted = true
    }

    Keys.onReleased: event => {
        if (event.isAutoRepeat) {
            return
        }
        switch (event.key) {
        case Qt.Key_Left:
            leftArrowHeld = false
            updateHorizontalRelease()
            break
        case Qt.Key_A:
            aKeyHeld = false
            updateHorizontalRelease()
            break
        case Qt.Key_Right:
            rightArrowHeld = false
            updateHorizontalRelease()
            break
        case Qt.Key_D:
            dKeyHeld = false
            updateHorizontalRelease()
            break
        case Qt.Key_Down:
            downArrowHeld = false
            if (!downHeld) {
                softDropTimer.stop()
            }
            break
        case Qt.Key_S:
            sKeyHeld = false
            if (!downHeld) {
                softDropTimer.stop()
            }
            break
        default:
            return
        }
        event.accepted = true
    }
}
