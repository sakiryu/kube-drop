import QtQuick
import QtTest
import KubeDrop
import KubeDropUI

Item {
    id: root

    width: 360
    height: 440

    Component {
        id: touchComp

        PlayTouchController {
            width: 360
            height: 420
            cellSize: 21
            flickWindowMs: 120
            upFlickWindowMs: 150
        }
    }

    Component {
        id: spyComp
        SignalSpy {}
    }

    TestCase {
        name: "PlayTouchController"
        when: windowShown

        function createController(pulseBoard) {
            const engine = testHelper.createFastEngine(4, 2, root)
            if (pulseBoard) {
                testHelper.setupPulseReadyBoard(engine)
            } else {
                testHelper.useConstantT(engine)
                engine.start(Engine.Endless)
            }
            const touch = createTemporaryObject(touchComp, root, { engine: engine })
            verify(touch !== null)
            waitForRendering(touch)
            return { engine: engine, touch: touch }
        }

        function test_splitTapRotatesCcwOnLeftAndCwOnRight() {
            const ctx = createController(false)
            compare(testHelper.activePieceRotation(ctx.engine), 0)

            // Left half tap -> CCW (0 -> 3)
            mouseClick(ctx.touch, 80, 200)
            compare(testHelper.activePieceRotation(ctx.engine), 3)

            // Right half tap -> CW (3 -> 0 -> 1)
            mouseClick(ctx.touch, 280, 200)
            compare(testHelper.activePieceRotation(ctx.engine), 0)
            mouseClick(ctx.touch, 280, 200)
            compare(testHelper.activePieceRotation(ctx.engine), 1)
        }

        function test_horizontalDragMovesByCellSize() {
            const ctx = createController(false)
            const startX = testHelper.activePieceX(ctx.engine)

            mousePress(ctx.touch, 150, 150)
            mouseMove(ctx.touch, 150 + 44, 150) // > 2 * 21 px
            mouseRelease(ctx.touch, 150 + 44, 150)

            compare(testHelper.activePieceX(ctx.engine), startX + 2)
        }

        function test_noSoftDropTeleportAfterFlickWindow() {
            const ctx = createController(false)
            const startY = testHelper.activePieceY(ctx.engine)

            // Drag 100px down (almost 5 cells) before flickWindowMs expires, then nudge past window.
            mousePress(ctx.touch, 180, 80)
            mouseMove(ctx.touch, 180, 180)
            wait(140)
            mouseMove(ctx.touch, 180, 182)

            // Capped initial arming step must advance at most 1 row (no multi-row teleport).
            compare(testHelper.activePieceY(ctx.engine), startY + 1)

            // Further drag of 1 cellSize (21 px) advances exactly 1 more row.
            mouseMove(ctx.touch, 180, 205)
            compare(testHelper.activePieceY(ctx.engine), startY + 2)

            const lockSpy = createTemporaryObject(spyComp, root,
                                                  { target: ctx.engine, signalName: "pieceLocked" })
            mouseRelease(ctx.touch, 180, 205)
            compare(lockSpy.count, 0) // didSoftDrop suppresses hardDrop on release
        }

        function test_curvedQuickDownFlickHardDropsWithoutSidewaysShift() {
            const ctx = createController(false)
            const lockSpy = createTemporaryObject(spyComp, root,
                                                  { target: ctx.engine, signalName: "pieceLocked" })
            const moveSpy = createTemporaryObject(spyComp, root,
                                                  { target: ctx.engine, signalName: "pieceMoved" })

            // Slight curved thumb arc (24px right, 90px down): vertical-dominant flick must
            // NOT shift horizontally and MUST hard-drop.
            mousePress(ctx.touch, 180, 100)
            mouseMove(ctx.touch, 188, 130)
            mouseMove(ctx.touch, 204, 190)
            mouseRelease(ctx.touch, 204, 190)

            compare(moveSpy.count, 0)
            compare(lockSpy.count, 1)
            compare(lockSpy.signalArguments[0][1], true) // hardDropped === true
        }

        function test_slideThenHardDrop() {
            const ctx = createController(false)
            const startX = testHelper.activePieceX(ctx.engine)
            const lockSpy = createTemporaryObject(spyComp, root,
                                                  { target: ctx.engine, signalName: "pieceLocked" })

            // Slide right 2 cells, then flick straight down in a single continuous gesture.
            mousePress(ctx.touch, 120, 100)
            mouseMove(ctx.touch, 164, 102)
            compare(testHelper.activePieceX(ctx.engine), startX + 2)
            mouseMove(ctx.touch, 166, 175)
            mouseRelease(ctx.touch, 166, 175)

            compare(lockSpy.count, 1)
            compare(lockSpy.signalArguments[0][1], true)
        }

        function test_flickUpTriggersPulseOnlyWithoutHorizontalDrag() {
            const ctx = createController(true)
            verify(ctx.engine.pulseAvailable)
            const pulseSpy = createTemporaryObject(spyComp, root,
                                                   { target: ctx.engine, signalName: "pulseTriggered" })

            // Slide horizontally first, then flick up -> must NOT fire Pulse accidentally.
            mousePress(ctx.touch, 160, 220)
            mouseMove(ctx.touch, 185, 220)
            mouseMove(ctx.touch, 185, 140)
            mouseRelease(ctx.touch, 185, 140)
            compare(pulseSpy.count, 0)
            verify(ctx.engine.pulseAvailable)

            // Straight upward flick fires Gravity Pulse.
            mousePress(ctx.touch, 180, 220)
            mouseMove(ctx.touch, 180, 140)
            mouseRelease(ctx.touch, 180, 140)
            compare(pulseSpy.count, 1)
        }
    }
}
