import QtQuick
import QtTest
import KubeDrop
import KubeDropUI

Item {
    id: root

    width: 360
    height: 640

    Component {
        id: overlayComp

        StatusOverlay {
            anchors.fill: parent
            endLockoutMs: 120
        }
    }

    Component {
        id: boardComp

        BoardView {
            cellSize: 21
        }
    }

    Component {
        id: backdropComp

        ArcadeBackdrop {
            width: 360
            height: 640
        }
    }

    Component {
        id: readoutComp

        StatReadout {
            width: 80
            label: "SCORE"
            value: "9999999999"
            valueSize: 10
        }
    }

    Component {
        id: spyComp
        SignalSpy {}
    }

    TestCase {
        name: "KubeDropComponents"
        when: windowShown

        function test_styleFormatTime() {
            compare(Style.formatTime(0), "00:00.0")
            compare(Style.formatTime(-250), "00:00.0")
            compare(Style.formatTime(950), "00:00.9")
            compare(Style.formatTime(65432), "01:05.4")
            compare(Style.formatTime(6000000), "100:00.0")
        }

        function test_statReadoutFitsLargeValuesWithoutOverflow() {
            const readout = createTemporaryObject(readoutComp, root)
            verify(readout !== null)
            waitForRendering(readout)

            const valueText = findChild(readout, "statValueText")
            verify(valueText !== null)
            verify(valueText.width > 0)
            verify(valueText.paintedWidth <= valueText.width + 1)
        }

        function test_arcadeBackdropLoadsTiledScanline() {
            const backdrop = createTemporaryObject(backdropComp, root)
            verify(backdrop !== null)
            waitForRendering(backdrop)

            const scanline = findChild(backdrop, "scanlineOverlay")
            verify(scanline !== null)
            compare(scanline.status, Image.Ready)
            compare(scanline.fillMode, Image.Tile)
            compare(scanline.sourceSize, Qt.size(4, 4))
        }

        function test_boardViewLoadsTiledDotsAndTriggersPulse() {
            const engine = testHelper.createFastEngine(4, 2, root)
            testHelper.setupPulseReadyBoard(engine)

            const board = createTemporaryObject(boardComp, root, { engine: engine })
            verify(board !== null)
            waitForRendering(board)

            const dotGrid = findChild(board, "wellDotGrid")
            verify(dotGrid !== null)
            compare(dotGrid.status, Image.Ready)
            compare(dotGrid.fillMode, Image.Tile)
            compare(dotGrid.sourceSize, Qt.size(21, 21))

            verify(engine.triggerPulse())
            const pulseWave = findChild(board, "pulseWave")
            const calloutLabel = findChild(board, "calloutLabel")
            verify(pulseWave !== null && calloutLabel !== null)
            tryVerify(() => pulseWave.visible, 200)
            verify(calloutLabel.text.indexOf("CASCADE") !== -1)
        }

        function test_statusOverlayStatesAndEndClickLockout() {
            const engine = testHelper.createFastEngine(4, 2, root)
            testHelper.useConstantO(engine)
            engine.start(Engine.Sprint40)

            const overlay = createTemporaryObject(overlayComp, root, { engine: engine })
            verify(overlay !== null)
            waitForRendering(overlay)

            const resumeSpy = createTemporaryObject(spyComp, root,
                                                    { target: overlay, signalName: "resumeRequested" })
            const restartSpy = createTemporaryObject(spyComp, root,
                                                     { target: overlay, signalName: "restartRequested" })

            // Playing -> overlay inactive
            verify(!overlay.active)

            // Paused -> heading "PAUSED", wait for fade-in visibility, primary button resumes
            engine.setPaused(true)
            verify(overlay.active)
            tryVerify(() => overlay.visible, 300)
            const heading = findChild(overlay, "modalHeading")
            const primaryBtn = findChild(overlay, "primaryActionButton")
            verify(heading !== null && primaryBtn !== null)
            compare(heading.text, "PAUSED")
            mouseClick(primaryBtn)
            compare(resumeSpy.count, 1)

            // Resume & clear 4 lines in Sprint40 -> Victory + newRecord badge + end click lockout
            engine.setPaused(false)
            overlay.newRecord = true
            testHelper.clearDoubleWithO(engine, true)
            testHelper.clearDoubleWithO(engine, false)
            tryCompare(engine, "state", Engine.Victory, 500)
            tryVerify(() => overlay.visible, 300)

            compare(heading.text, "STAGE CLEAR!")
            const badge = findChild(overlay, "newRecordBadge")
            verify(badge !== null && badge.visible)
            verify(overlay.endButtonsLocked)

            // Click during lockout window must NOT restart accidentally.
            mouseClick(primaryBtn)
            compare(restartSpy.count, 0)

            // After lockout expires, clicking PLAY AGAIN emits restartRequested.
            tryCompare(overlay, "endButtonsLocked", false, 500)
            mouseClick(primaryBtn)
            compare(restartSpy.count, 1)
        }
    }
}
