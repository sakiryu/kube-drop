# KubeDrop

KubeDrop is a falling-block puzzle game written with C++20, Qt 6, and Felgo 4. The game logic lives in plain C++ so it can be tested headlessly, while Felgo and QML handle rendering, input, audio, and local persistence. A full QDoc developer tutorial and C++ API reference lives in `docs/kubedrop.qdoc` (`cmake --build build --target docs`).

<p align="center">
  <img src="docs/images/menu-screen.png" alt="KubeDrop title screen" height="360" />
  <img src="docs/images/gameplay-screen.png" alt="KubeDrop gameplay" height="360" />
  <img src="docs/images/pulse-ready.png" alt="Gravity Pulse ready" height="360" />
  <img src="docs/images/pause-overlay.png" alt="Pause overlay" height="360" />
</p>

## Gameplay

KubeDrop follows modern falling-block rules with a 7-bag randomizer, SRS wall kicks, a ghost landing preview, Hold and Next slots, and capped lock delay. It has two modes:

- **Endless**: rising gravity speed, combo scoring, and a saved high score.
- **Sprint 40L**: clear 40 lines as fast as possible against a stopwatch.

Clearing 4 lines charges **Gravity Pulse**, which drops every floating locked block straight down through any gaps underneath to clear overhangs and trigger cascades. When no gaps exist, the button stays disabled (`NO GAPS`).

### Controls

- **Desktop:** `A`/`D` or `Left`/`Right` move, `S`/`Down` soft drop, `Space` hard drop, `C`/`Shift` hold, `W`/`X`/`Up` CW, `Z` CCW, `E`/`Enter` Gravity Pulse, `P`/`Esc` pause, `R` restart, `M` mute.
- **Touch:** drag horizontally to move, hold down to soft drop, flick down to hard drop, flick up for Gravity Pulse, tap left/right half to rotate CCW/CW, tap `HOLD` to swap.

## Project Layout

<p align="center">
  <img src="docs/images/architecture.png" alt="KubeDrop architecture" width="760" />
</p>

- `src/core/` (`KubeDropCore`): pure C++20 rules core (no Qt headers).
- `src/model/` & `src/engine/` (`KubeDropEngine`, URI `KubeDrop`): static QML module shared by app and tests.
- `src/ui/` & `qml/` (`appKubeDrop`, URI `KubeDropUI`): Felgo scenes, components, and C++ `BlockImageProvider`.
- `tests/`: 47 headless CTest cases (`TestCore`: 9, `TestEngine`: 21, `TestQml`: 17 offscreen `QtQuickTest`).
- `docs/`: QDoc tutorial and C++ API reference (`docs/kubedrop.qdoc`).

## Requirements

- Felgo 4 SDK (developed and tested on Felgo 4.4.0 / Qt 6.8.3)
- CMake 3.22+, Ninja, and a C++20 compiler (MinGW GCC 13, MSVC 2022, or Clang)

## Building and Running

In Qt Creator, open `CMakeLists.txt` with a Felgo 4 Desktop kit, build, and run `appKubeDrop`.

From the command line, first make sure your Felgo 4 kit is on `PATH` (Windows PowerShell) or passed via `-DCMAKE_PREFIX_PATH` (macOS / Linux):

```powershell
# Windows (PowerShell / MinGW)
$env:PATH = "C:\Felgo\Felgo\mingw_64\bin;C:\Felgo\Tools\mingw1310_64\bin;C:\Felgo\Tools\CMake_64\bin;C:\Felgo\Tools\Ninja;$env:PATH"
cmake -S . -B build -G Ninja

# macOS / Linux (e.g. ~/Felgo/Felgo/macos or ~/Felgo/Felgo/gcc_64)
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$HOME/Felgo/Felgo/gcc_64"
```

Then build, lint, test, and run:

```bash
cmake --build build --target appKubeDrop TestCore TestEngine TestQml appKubeDrop_qmllint
ctest --test-dir build --output-on-failure
./build/appKubeDrop   # .\build\appKubeDrop.exe on Windows
```

### Build Options & Docs

```bash
# Felgo QML Hot Reload
cmake -S . -B build-live -G Ninja -DKUBEDROP_ENABLE_HOT_RELOAD=ON
cmake --build build-live --target appKubeDrop

# Publish build
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DPRODUCT_STAGE=publish
cmake --build build-release --target appKubeDrop

# AddressSanitizer (MSVC, Clang, or Linux GCC)
cmake -S . -B build-asan -DKUBEDROP_ENABLE_ASAN=ON
cmake --build build-asan --target TestCore TestEngine
ctest --test-dir build-asan --output-on-failure

# HTML tutorial & C++ API docs (writes build/docs/html/index.html)
cmake --build build --target docs
```

## Licenses and Formatting

- Follows the [Qt Coding Style](https://wiki.qt.io/Qt_Coding_Style) (`.clang-format`, warning-free under `-Wall -Wextra -Wpedantic` / `/W4`) and [Qt QML Coding Conventions](https://doc.qt.io/qt-6/qml-codingconventions.html) (zero project `qmllint` warnings).
- Bundled fonts (`Press Start 2P`, `Silkscreen`) use the SIL Open Font License 1.1 (`assets/fonts/OFL-*.txt`). All WAV files in `assets/audio/` were synthesized specifically for this project.
