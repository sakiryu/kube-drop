import QtQuick
import QtTest
import KubeDrop
import KubeDropUI

Item {
    id: root

    width: 360
    height: 640

    Component {
        id: keyboardHostComponent

        Item {
            id: host

            property Engine engine: null
            property alias controller: ctrl

            width: 200
            height: 200
            focus: true
            Keys.forwardTo: [ctrl]

            PlayKeyboardController {
                id: ctrl

                engine: host.engine
                endInputLockoutMs: 120
            }
        }
    }

    TestCase {
        name: "PlayKeyboardController"
        when: windowShown

        function createHost() {
            const engine = testHelper.createFastEngine(4, 2, root)
            testHelper.useConstantT(engine)
            engine.start(Engine.Endless)
            const host = createTemporaryObject(keyboardHostComponent, root, { engine: engine })
            verify(host !== null)
            host.forceActiveFocus()
            waitForRendering(host)
            return { engine: engine, host: host, ctrl: host.controller }
        }

        function test_dasAndArrRepeatAndDualKeyRelease() {
            const ctx = createHost()
            const startX = testHelper.activePieceX(ctx.engine)

            // Hold both Left and A; releasing A while Left stays held must NOT stop movement.
            keyPress(Qt.Key_Left)
            compare(testHelper.activePieceX(ctx.engine), startX - 1)
            verify(ctx.ctrl.leftHeld)

            keyPress(Qt.Key_A)
            compare(testHelper.activePieceX(ctx.engine), startX - 1) // no duplicate step/DAS reset

            keyRelease(Qt.Key_A)
            verify(ctx.ctrl.leftHeld)
            compare(ctx.ctrl.horizontalDir, -1)

            // Wait past DAS (150ms) + ARR (45ms) and verify piece continued moving left.
            tryVerify(() => testHelper.activePieceX(ctx.engine) <= startX - 2, 500)

            keyRelease(Qt.Key_Left)
            verify(!ctx.ctrl.leftHeld)
            compare(ctx.ctrl.horizontalDir, 0)
        }

        function test_dualDownKeyReleaseKeepsSoftDropAlive() {
            const ctx = createHost()
            const startY = testHelper.activePieceY(ctx.engine)

            keyPress(Qt.Key_Down)
            compare(testHelper.activePieceY(ctx.engine), startY + 1)
            keyPress(Qt.Key_S)
            keyRelease(Qt.Key_S)
            verify(ctx.ctrl.downHeld)

            tryVerify(() => testHelper.activePieceY(ctx.engine) >= startY + 2, 400)

            keyRelease(Qt.Key_Down)
            verify(!ctx.ctrl.downHeld)
        }

        function test_endStateLockoutBlocksConfirmAndEscAllowsRAndM() {
            const ctx = createHost()
            const menuSpy = createTemporaryObject(signalSpyComp, root,
                                                  { target: ctx.ctrl, signalName: "menuRequested" })
            const soundSpy = createTemporaryObject(signalSpyComp, root,
                                                   { target: ctx.ctrl, signalName: "soundToggled" })

            testHelper.driveToOver(ctx.engine)
            compare(ctx.engine.state, Engine.Over)
            verify(ctx.ctrl.endInputLocked)

            // During lockout window, Space / Return / Escape must be swallowed.
            keyClick(Qt.Key_Space)
            keyClick(Qt.Key_Return)
            keyClick(Qt.Key_Escape)
            compare(ctx.engine.state, Engine.Over)
            compare(menuSpy.count, 0)

            // M (audio toggle) remains live during lockout.
            keyClick(Qt.Key_M)
            compare(soundSpy.count, 1)

            // R (intentional quick restart) remains live during lockout.
            keyClick(Qt.Key_R)
            compare(ctx.engine.state, Engine.Playing)
            verify(!ctx.ctrl.endInputLocked)

            // Enter Over again, wait past lockout, then Space restarts.
            testHelper.driveToOver(ctx.engine)
            compare(ctx.engine.state, Engine.Over)
            tryCompare(ctx.ctrl, "endInputLocked", false, 500)
            keyClick(Qt.Key_Space)
            compare(ctx.engine.state, Engine.Playing)

            // Enter Over again, wait past lockout, then Escape emits menuRequested.
            testHelper.driveToOver(ctx.engine)
            compare(ctx.engine.state, Engine.Over)
            tryCompare(ctx.ctrl, "endInputLocked", false, 500)
            keyClick(Qt.Key_Escape)
            compare(menuSpy.count, 1)
        }

        function test_pauseResumeAndInputResetOnDisable() {
            const ctx = createHost()

            keyPress(Qt.Key_Right)
            verify(ctx.ctrl.rightHeld)

            // Disabling the controller simulates losing active scene/focus and clears held keys.
            ctx.ctrl.enabled = false
            verify(!ctx.ctrl.rightHeld)
            compare(ctx.ctrl.horizontalDir, 0)
            ctx.ctrl.enabled = true

            // Pause via P, then resume via Space.
            keyClick(Qt.Key_P)
            compare(ctx.engine.state, Engine.Paused)
            keyClick(Qt.Key_Space)
            compare(ctx.engine.state, Engine.Playing)
        }
    }

    Component {
        id: signalSpyComp
        SignalSpy {}
    }
}
