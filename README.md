# KubeDrop

A neon-arcade falling-block puzzle game built with **C++17**, **Qt 6**, and **Felgo 4**, demonstrating clean three-layer C++/QML separation, headless unit testing, and a complete **QDoc** developer tutorial with cross-linked C++ API reference.

<p align="center">
  <img src="docs/images/menu-screen.png" alt="KubeDrop Title Screen" height="360" />
  <img src="docs/images/gameplay-screen.png" alt="KubeDrop Gameplay" height="360" />
  <img src="docs/images/pulse-ready.png" alt="Gravity Pulse Ready" height="360" />
  <img src="docs/images/pause-overlay.png" alt="Pause Overlay" height="360" />
</p>

## Features

- **Classic & Modern Mechanics:** 7-bag piece generator, full SRS (Super Rotation System) wall kicks, Ghost landing outline, Hold & Next slots, anti-stall lock delay (400 ms, capped at 12 resets per lowest row), and level-based gravity curves.
- **Signature Mechanic — Gravity Pulse:** Clearing 4 lines charges the neon Pulse meter. Triggering Pulse (`E` / `Enter` / swipe up / `PULSE` button) collapses all floating blocks straight down column-by-column through gaps to rescue messy stacks or chain high-scoring **Cascade** clears (and prevents wasted activation when there are no gaps).
- **Two Modes:** **Endless** (marathon scoring & combo tracking) and **Sprint 40L** (clear 40 lines against a high-precision `QElapsedTimer` stopwatch).
- **Neon Pixel Arcade UI:** Bundled SIL OFL retro pixel fonts (`Press Start 2P` & `Silkscreen`), GPU-cached `Canvas` CRT backdrop, beveled 8-bit jewel blocks, hard-drop & Pulse animations, and 7 original synthesized 44.1 kHz WAV sound effects.
- **Cross-Platform UX:** Portrait Felgo `GameWindow` with desktop keyboard controls (`A`/`D`/Arrows, `W`/`X`/`Z`, `Space`, `C`/`Shift`, `E`/`Enter`, `P`/`Esc`), mobile touch gestures (drag, tap-to-rotate, flick down/up), persistent high scores via Felgo `Storage`, and mobile lifecycle handling (`onApplicationPaused`, hardware back button).

## Architecture

<p align="center">
  <img src="docs/images/architecture.png" alt="KubeDrop Three-Layer Architecture" width="760" />
</p>

KubeDrop keeps rules strictly separated from presentation:

- **Pure C++17 Core (`src/core/`)** — Zero Qt dependencies (`KubeDropCore`).
  - `Tetromino.h` — Value types and `constexpr` SRS shape & wall-kick lookup tables.
  - `Board.h` / `Board.cpp` — 10×20 flat `std::array` grid, collision checks, locking, line clearing, ghost projection, and `applyGravityCascade()`.
- **Qt 6 / QML Bridge (`src/model/`, `src/engine/`)** — Static QML module (`KubeDropEngine`, `URI KubeDrop`) shared by both the app and tests.
  - `BoardModel.h` / `BoardModel.cpp` — `QAbstractListModel` (`QML_ELEMENT`, `QML_UNCREATABLE`) emitting diffed contiguous `dataChanged()` spans with exact role filters.
  - `Engine.h` / `Engine.cpp` — Single `QML_ELEMENT` controller managing event-driven `QTimer`s, 7-bag queue, Hold/Next, Gravity Pulse, scoring, and modes, with `Engine::Config` & `PieceGenerator` dependency injection for black-box testing.
- **Felgo 4 / QML Presentation (`qml/`)** — Thin declarative UI (`appKubeDrop`, `URI KubeDropUI`): `Main.qml`, `common/Style.qml`, `scenes/{MenuScene,PlayScene}.qml`, and 7 reusable components under `qml/components/`.
- **Headless Tests (`tests/`)** — 24 `QTest` tests (`TestCore` + black-box `TestEngine`, including `QAbstractItemModelTester` and live `QQmlComponent` loading of `import KubeDrop`).
- **Developer Tutorial (`docs/`)** — Step-by-step QDoc tutorial (`docs/kubedrop.qdoc`, `docs/kubedrop.qdocconf`, `docs/style/kubedrop.css`) plus cross-linked C++ API docs.

## Prerequisites

- **Felgo 4 SDK** (tested with Felgo 4.4.0 / Qt 6.8.3)
- **CMake 3.22+**, **Ninja**, and a **C++17** compiler (MinGW GCC 13, MSVC 2022, or Clang)
- **QDoc** (included with Qt 6 / Felgo) to regenerate the HTML documentation

## Build, Test & Run

### Qt Creator

Open `CMakeLists.txt` with your Felgo 4 Desktop kit, build, and run `appKubeDrop`.

### Command Line (Windows MinGW / Felgo 4.4)

```powershell
# Add Felgo Qt, MinGW, CMake, and Ninja to PATH
$env:PATH = "C:\Felgo\Felgo\mingw_64\bin;C:\Felgo\Tools\mingw1310_64\bin;C:\Felgo\Tools\CMake_64\bin;C:\Felgo\Tools\Ninja;$env:PATH"

# Configure and build app, tests, and QML linter
cmake -S . -B build -G Ninja
cmake --build build --target appKubeDrop TestCore TestEngine appKubeDrop_qmllint

# Run headless unit & QML integration tests (24 tests)
ctest --test-dir build --output-on-failure

# Launch KubeDrop
.\build\appKubeDrop.exe
```

### Publish Build (Hides Felgo Test Menu Bar)

```powershell
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DPRODUCT_STAGE=publish
cmake --build build-release --target appKubeDrop
```

### Optional AddressSanitizer Build (MSVC / Clang / Linux GCC)

```bash
cmake -S . -B build-asan -DKUBEDROP_ENABLE_ASAN=ON
cmake --build build-asan --target TestCore TestEngine
ctest --test-dir build-asan --output-on-failure
```

## Generating the QDoc Tutorial (HTML)

The CMake `docs` target runs QDoc with your kit's Qt 6 include paths and writes the HTML tutorial and API reference to `docs/html/`:

```powershell
cmake --build build --target docs
```

Open `docs/html/index.html` in a browser to read the tutorial and browse the generated `KubeDrop::Board`, `KubeDrop::BoardModel`, and `KubeDrop::Engine` API pages.

## Coding Standards

- **C++:** [Qt C++ Coding Style](https://wiki.qt.io/Qt_Coding_Style) enforced via `.clang-format`, warning-free under `-Wall -Wextra -Wpedantic` (GCC/Clang) and `/W4` (MSVC).
- **QML:** [Qt/Felgo QML Coding Conventions](https://doc.qt.io/qt-6/qml-codingconventions.html), verified with `qmllint`.
- **Fonts & Audio:** Bundled pixel fonts are licensed under the SIL Open Font License 1.1 (`assets/fonts/OFL-*.txt`); all WAV audio effects are original synthesized assets.
