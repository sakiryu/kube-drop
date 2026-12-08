import QtQuick
import KubeDrop

// Touch gesture controller for horizontal drag, soft drop, flick hard-drop / Pulse,
// and 50/50 split tap rotation (left half = CCW, right half = CW).
MouseArea {
    id: root

    required property Engine engine
    property real cellSize: 21

    property int flickWindowMs: 220
    property int upFlickWindowMs: 240
    property real flickDistancePx: 54
    property real verticalDominanceRatio: 1.4
    property real tapTolerancePx: 14
    property int tapWindowMs: 280

    readonly property real horizontalStep: Math.max(1, cellSize)
    readonly property real verticalStep: Math.max(1, cellSize)

    property real pressX: 0
    property real pressY: 0
    property real anchorX: 0
    property real anchorY: 0
    property real flickStartX: 0
    property real flickStartY: 0
    property double pressTime: 0
    property double flickStartTime: 0
    property bool didHorizontalDrag: false
    property bool didSoftDrop: false
    property bool softDropArmed: false

    enabled: root.engine.state === Engine.Playing

    onPressed: mouse => {
        pressX = anchorX = flickStartX = mouse.x
        pressY = anchorY = flickStartY = mouse.y
        pressTime = flickStartTime = Date.now()
        didHorizontalDrag = false
        didSoftDrop = false
        softDropArmed = false
    }

    onPositionChanged: mouse => {
        if (!pressed || root.engine.state !== Engine.Playing) {
            return
        }

        const now = Date.now()
        const segElapsed = now - flickStartTime
        const segDx = mouse.x - flickStartX
        const segDy = mouse.y - flickStartY

        // Suppress horizontal wobble during an early fast vertical-dominant flick so a
        // slightly curved thumb swipe does not shift columns or cancel a hard drop.
        const inEarlyVerticalFlick = !didSoftDrop
            && segElapsed < flickWindowMs
            && Math.abs(segDy) >= verticalStep
            && Math.abs(segDy) > Math.abs(segDx) * verticalDominanceRatio

        if (!inEarlyVerticalFlick) {
            let movedHorizontally = false
            while (mouse.x - anchorX >= horizontalStep) {
                root.engine.moveRight()
                anchorX += horizontalStep
                didHorizontalDrag = true
                movedHorizontally = true
            }
            while (mouse.x - anchorX <= -horizontalStep) {
                root.engine.moveLeft()
                anchorX -= horizontalStep
                didHorizontalDrag = true
                movedHorizontally = true
            }
            if (movedHorizontally) {
                // Re-anchor vertical tracking after each horizontal step so vertical drift
                // never accumulates into a multi-row soft-drop teleport. When not already
                // soft-dropping, also reset the flick origin for slide-then-hard-drop.
                anchorY = mouse.y
                if (!didSoftDrop) {
                    flickStartX = mouse.x
                    flickStartY = mouse.y
                    flickStartTime = now
                    softDropArmed = false
                }
            }
        }

        // Wait until the quick-flick window passes before starting continuous soft drop,
        // capping the initial step to 1 row so pre-window drift doesn't teleport the piece.
        if (now - flickStartTime >= flickWindowMs) {
            if (!softDropArmed) {
                softDropArmed = true
                if (mouse.y - anchorY >= verticalStep) {
                    root.engine.softDrop()
                    didSoftDrop = true
                    anchorY = mouse.y
                }
            } else {
                while (mouse.y - anchorY >= verticalStep) {
                    root.engine.softDrop()
                    anchorY += verticalStep
                    didSoftDrop = true
                }
            }
        }
    }

    onReleased: mouse => {
        if (root.engine.state !== Engine.Playing || didSoftDrop) {
            return
        }

        const now = Date.now()
        const segDx = mouse.x - flickStartX
        const segDy = mouse.y - flickStartY
        const segElapsed = now - flickStartTime
        const segVerticalDominant = Math.abs(segDy) > Math.abs(segDx) * verticalDominanceRatio

        // Quick downward flick triggers hard drop (standalone or after a horizontal slide).
        if (segVerticalDominant && segDy >= flickDistancePx && segElapsed < flickWindowMs) {
            root.engine.hardDrop()
            return
        }

        if (didHorizontalDrag) {
            return
        }

        const totalDx = mouse.x - pressX
        const totalDy = mouse.y - pressY
        const elapsed = now - pressTime
        const verticalDominant = Math.abs(totalDy) > Math.abs(totalDx) * verticalDominanceRatio

        // Quick upward flick triggers Gravity Pulse (blocked after horizontal drags).
        if (verticalDominant && totalDy <= -flickDistancePx && elapsed <= upFlickWindowMs) {
            root.engine.triggerPulse()
        } else if (Math.abs(totalDx) < tapTolerancePx
                && Math.abs(totalDy) < tapTolerancePx
                && elapsed < tapWindowMs) {
            if (mouse.x < width / 2) {
                root.engine.rotateCounterClockwise()
            } else {
                root.engine.rotateClockwise()
            }
        }
    }
}
