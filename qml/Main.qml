import Felgo
import QtQuick
import KubeDrop
import KubeDropUI

GameWindow {
    id: root

    property bool lastRoundWasRecord: false
    readonly property bool mobilePlatform: Qt.platform.os === "android" || Qt.platform.os === "ios"
    readonly property bool desktopHints: !mobilePlatform

    // Felgo's GameWindow exposes soundEnabled on settings at runtime (not declared in felgo.qmltypes).
    // qmllint disable unqualified missing-property
    readonly property bool audioEnabled: settings.soundEnabled

    function toggleAudio(): void {
        settings.soundEnabled = !settings.soundEnabled
    }
    // qmllint enable unqualified missing-property

    function triggerImpactHaptic(): void {
        if (root.mobilePlatform) {
            NativeUtils.provideImpactFeedback()
        }
    }

    function returnToMenu(): void {
        gameEngine.stop()
        root.state = "menu"
    }

    component Sfx: GameSoundEffect {
        required property string clip
        source: Qt.resolvedUrl("../assets/audio/" + clip + ".wav")
    }

    width: 420
    height: 740
    screenWidth: 420
    screenHeight: 740
    storeWindowGeometry: false
    state: "menu"
    activeScene: menuScene

    Component.onCompleted: {
        if (root.mobilePlatform) {
            NativeUtils.preferredScreenOrientation = NativeUtils.ScreenOrientationPortrait
        }
    }

    Component.onDestruction: {
        if (root.mobilePlatform) {
            NativeUtils.displaySleepEnabled = true
        }
    }

    // C++ simulation engine registered via QML_ELEMENT
    Engine {
        id: gameEngine

        onStateChanged: {
            if (gameEngine.state === Engine.Playing || gameEngine.state === Engine.Idle) {
                root.lastRoundWasRecord = false
            }
            if (root.mobilePlatform) {
                NativeUtils.displaySleepEnabled =
                    gameEngine.state !== Engine.Playing && gameEngine.state !== Engine.LineClearing
            }
        }
        onPieceMoved: moveSound.play()
        onPieceRotated: rotateSound.play()
        onPieceLocked: (dropDistance, hardDropped) => {
            lockSound.play()
            if (hardDropped) {
                root.triggerImpactHaptic()
            }
        }
        onPulseTriggered: {
            pulseSound.play()
            root.triggerImpactHaptic()
        }
        onLinesCleared: {
            clearSound.play()
            root.triggerImpactHaptic()
        }
        onLevelUp: levelUpSound.play()
        onEnded: (finalScore, totalLines) => {
            overSound.play()
            root.lastRoundWasRecord = gameEngine.mode === Engine.Endless
                && recordStore.recordEndless(finalScore, totalLines)
        }
        onWon: elapsedMs => {
            levelUpSound.play()
            root.lastRoundWasRecord = recordStore.recordSprint(elapsedMs)
        }
    }

    // Persistent high scores & best Sprint time via Felgo Storage
    Storage {
        id: recordStore

        property int bestEndlessScore: 0
        property int bestEndlessLines: 0
        property int bestSprintMs: 0

        databaseName: "kubedrop_records"

        Component.onCompleted: {
            bestEndlessScore = Number(getValue("bestEndlessScore")) || 0
            bestEndlessLines = Number(getValue("bestEndlessLines")) || 0
            bestSprintMs = Number(getValue("bestSprintMs")) || 0
        }

        function recordEndless(score: int, lines: int): bool {
            let improved = false
            if (score > bestEndlessScore) {
                bestEndlessScore = score
                setValue("bestEndlessScore", score)
                improved = true
            }
            if (lines > bestEndlessLines) {
                bestEndlessLines = lines
                setValue("bestEndlessLines", lines)
            }
            return improved
        }

        function recordSprint(elapsedMs: int): bool {
            if (elapsedMs > 0 && (bestSprintMs === 0 || elapsedMs < bestSprintMs)) {
                bestSprintMs = elapsedMs
                setValue("bestSprintMs", elapsedMs)
                return true
            }
            return false
        }
    }

    // Synthesized sound effects respecting Felgo's persistent settings.soundEnabled
    Sfx { id: moveSound; clip: "move" }
    Sfx { id: rotateSound; clip: "rotate" }
    Sfx { id: lockSound; clip: "lock" }
    Sfx { id: pulseSound; clip: "pulse" }
    Sfx { id: clearSound; clip: "clear" }
    Sfx { id: levelUpSound; clip: "levelup" }
    Sfx { id: overSound; clip: "over" }

    // Auto-pause active play when the application pauses or moves to background
    onApplicationPaused: {
        if (root.state === "play") {
            gameEngine.setPaused(true)
        }
    }

    // Handle quit confirmation dialog from hardware back button on MenuScene
    Connections {
        target: NativeUtils

        function onMessageBoxFinished(accepted: bool): void {
            if (accepted && root.activeScene === menuScene) {
                Qt.quit()
            }
        }
    }

    // Shared background hosted once behind both scenes (full window across safe-area insets)
    Scene {
        id: backdropScene

        width: 360
        height: 640
        z: -1

        ArcadeBackdrop {
            anchors.fill: backdropScene.fullWindowAnchorItem
        }
    }

    MenuScene {
        id: menuScene

        enabled: root.state === "menu"
        bestEndlessScore: recordStore.bestEndlessScore
        bestEndlessLines: recordStore.bestEndlessLines
        bestSprintMs: recordStore.bestSprintMs
        soundEnabled: root.audioEnabled
        desktopHints: root.desktopHints

        onStartRequested: selectedMode => {
            gameEngine.start(selectedMode)
            root.state = "play"
        }

        onSoundToggled: root.toggleAudio()

        onBackButtonPressed: {
            NativeUtils.displayMessageBox(qsTr("Quit KubeDrop?"), "", 2) // 2 = Yes / No buttons
        }
    }

    PlayScene {
        id: playScene

        enabled: root.state === "play"
        engine: gameEngine
        soundEnabled: root.audioEnabled
        desktopHints: root.desktopHints
        newRecord: root.lastRoundWasRecord

        onMenuRequested: root.returnToMenu()
        onSoundToggled: root.toggleAudio()

        onBackButtonPressed: {
            if (gameEngine.state === Engine.Playing || gameEngine.state === Engine.LineClearing) {
                gameEngine.setPaused(true)
            } else {
                root.returnToMenu()
            }
        }
    }

    states: [
        State {
            name: "menu"
            PropertyChanges {
                menuScene.opacity: 1
                root.activeScene: menuScene
            }
        },
        State {
            name: "play"
            PropertyChanges {
                playScene.opacity: 1
                root.activeScene: playScene
            }
        }
    ]
}
