import QtQuick
import QtTest
import KubeDrop
import KubeDropUI

Item {
    id: root

    width: 360
    height: 640

    Component {
        id: menuSceneComp

        MenuScene {
            opacity: 1
        }
    }

    Component {
        id: playSceneComp

        PlayScene {
            opacity: 1
        }
    }

    Component {
        id: spyComp
        SignalSpy {}
    }

    TestCase {
        name: "KubeDropScenes"
        when: windowShown

        function test_menuSceneDesktopHintsAndKeyboardNav() {
            const menu = createTemporaryObject(menuSceneComp, root, { desktopHints: false })
            verify(menu !== null)
            waitForRendering(menu)

            const footerTip = findChild(menu, "footerTip")
            verify(footerTip !== null)
            verify(footerTip.text.indexOf("FLICK UP") !== -1)
            verify(footerTip.text.indexOf("[E]") === -1)

            menu.desktopHints = true
            verify(footerTip.text.indexOf("PRESS [E]") !== -1)

            const startSpy = createTemporaryObject(spyComp, root,
                                                   { target: menu, signalName: "startRequested" })
            menu.forceActiveFocus()
            compare(menu.selectedMode, Engine.Endless)
            keyClick(Qt.Key_Right)
            compare(menu.selectedMode, Engine.Sprint40)
            keyClick(Qt.Key_Return)
            compare(startSpy.count, 1)
            compare(startSpy.signalArguments[0][0], Engine.Sprint40)
        }

        function test_playSceneMenuButtonPausesMidRoundAndExitsWhenIdle() {
            const engine = testHelper.createFastEngine(4, 2, root)
            testHelper.useConstantT(engine)
            engine.start(Engine.Endless)

            const play = createTemporaryObject(playSceneComp, root,
                                               { engine: engine, desktopHints: false })
            verify(play !== null)
            waitForRendering(play)

            const menuSpy = createTemporaryObject(spyComp, root,
                                                  { target: play, signalName: "menuRequested" })
            const hintFooter = findChild(play, "controlHintFooter")
            verify(hintFooter !== null)
            verify(hintFooter.text.indexOf("TAP L/R ROT") !== -1)

            play.desktopHints = true
            verify(hintFooter.text.indexOf("SPACE DROP") !== -1)
            play.desktopHints = false

            const menuBtn = findChild(play, "menuButton")
            verify(menuBtn !== null)

            // Mid-round MENU click must pause instead of wiping the run.
            mouseClick(menuBtn)
            compare(engine.state, Engine.Paused)
            compare(menuSpy.count, 0)

            // When Idle (no active round), MENU click emits menuRequested directly.
            engine.stop()
            compare(engine.state, Engine.Idle)
            mouseClick(menuBtn)
            compare(menuSpy.count, 1)
        }
    }
}
