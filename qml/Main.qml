import Felgo
import QtQuick
import KubeDrop
import KubeDropUI

GameWindow {
    id: root

    property bool lastRoundWasRecord: false

    // Felgo's GameWindow exposes soundEnabled on settings at runtime (not declared in felgo.qmltypes).
    // qmllint disable unqualified missing-property
    readonly property bool audioEnabled: settings.soundEnabled

    function toggleAudio(): void {
        settings.soundEnabled = !settings.soundEnabled
    }
    // qmllint enable unqualified missing-property

    screenWidth: 420
    screenHeight: 740
    state: "menu"
    activeScene: menuScene

    // C++ simulation engine registered via QML_ELEMENT
    Engine {
        id: engine

        onStateChanged: {
            if (engine.state === Engine.Playing) {
                root.lastRoundWasRecord = false
            }
        }
        onPieceMoved: moveSound.play()
        onPieceRotated: rotateSound.play()
        onPieceLocked: (dropDistance, hardDropped) => {
            lockSound.play()
        }
        onPulseTriggered: (settledCells, cascadeLines) => {
            pulseSound.play()
        }
        onLinesCleared: (count, combo, rows) => {
            clearSound.play()
        }
        onLevelUp: newLevel => {
            levelUpSound.play()
        }
        onEnded: (finalScore, totalLines) => {
            overSound.play()
            if (engine.mode === Engine.Endless) {
                root.lastRoundWasRecord = recordStore.recordEndless(finalScore, totalLines)
            } else {
                root.lastRoundWasRecord = false
            }
        }
        onWon: (elapsedMs, finalScore) => {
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
    GameSoundEffect {
        id: moveSound
        source: Qt.resolvedUrl("../assets/audio/move.wav")
    }

    GameSoundEffect {
        id: rotateSound
        source: Qt.resolvedUrl("../assets/audio/rotate.wav")
    }

    GameSoundEffect {
        id: lockSound
        source: Qt.resolvedUrl("../assets/audio/lock.wav")
    }

    GameSoundEffect {
        id: pulseSound
        source: Qt.resolvedUrl("../assets/audio/pulse.wav")
    }

    GameSoundEffect {
        id: clearSound
        source: Qt.resolvedUrl("../assets/audio/clear.wav")
    }

    GameSoundEffect {
        id: levelUpSound
        source: Qt.resolvedUrl("../assets/audio/levelup.wav")
    }

    GameSoundEffect {
        id: overSound
        source: Qt.resolvedUrl("../assets/audio/over.wav")
    }

    // Auto-pause active play when the application pauses or moves to background
    onApplicationPaused: {
        if (root.state === "play") {
            engine.setPaused(true)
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

    MenuScene {
        id: menuScene

        bestEndlessScore: recordStore.bestEndlessScore
        bestEndlessLines: recordStore.bestEndlessLines
        bestSprintMs: recordStore.bestSprintMs
        soundEnabled: root.audioEnabled

        onStartRequested: selectedMode => {
            root.lastRoundWasRecord = false
            engine.start(selectedMode)
            root.state = "play"
        }

        onSoundToggled: root.toggleAudio()

        onBackButtonPressed: {
            NativeUtils.displayMessageBox(qsTr("Quit KubeDrop?"), "", 2)
        }
    }

    PlayScene {
        id: playScene

        engine: engine
        soundEnabled: root.audioEnabled
        desktopHints: Qt.platform.os !== "android" && Qt.platform.os !== "ios"
        newRecord: root.lastRoundWasRecord

        onMenuRequested: {
            engine.stop()
            root.lastRoundWasRecord = false
            root.state = "menu"
        }

        onSoundToggled: root.toggleAudio()

        onBackButtonPressed: {
            if (engine.state === Engine.Playing || engine.state === Engine.LineClearing) {
                engine.setPaused(true)
            } else {
                engine.stop()
                root.lastRoundWasRecord = false
                root.state = "menu"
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
