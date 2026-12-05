# KubeDrop

A polished falling-block puzzle game built with **C++17**, **Qt 6**, and **Felgo 4**, demonstrating clean C++/QML separation, deterministic core logic with unit tests, and an accompanying **QDoc** developer tutorial.

## Features (Planned)

- **Classic & Modern Mechanics:** 7-bag piece generator, SRS (Super Rotation System) wall kicks, Ghost piece preview, Hold slot, lock delay, and level-based gravity curves.
- **Two Modes:** **Endless** (marathon scoring) and **Sprint 40L** (clear 40 lines as fast as possible).
- **Cross-Platform UX:** Responsive portrait/landscape Felgo `GameWindow` layout with safe-area support, mobile touch gestures (drag, tap-to-rotate, swipe-down hard drop), and full desktop keyboard controls.
- **Felgo Integration:** Multi-scene navigation, persistent high scores & settings via Felgo `Storage`, sound effects & music, and visual feedback animations.

## Architecture

KubeDrop intentionally favors **simplicity and clarity** with a strict boundary between rules and presentation:

- **Pure C++ Core (`src/core/`)** — Zero Qt dependencies; fully deterministic and unit-testable.
  - `Tetromino.h` — Value types and `constexpr` shape & SRS wall-kick lookup tables.
  - `Board.h/.cpp` — 10×20 grid state, collision detection, locking, line clearing, and ghost projection.
- **Qt/QML Bridge (`src/model/`, `src/engine/`)**
  - `BoardModel.h/.cpp` — Thin `QAbstractListModel` exposing cell states with minimal diffed updates.
  - `Engine.h/.cpp` — Single `QML_ELEMENT` entry point managing timers, 7-bag queue, Hold/Next, scoring, modes, and state signals.
- **Felgo/QML UI (`qml/`)** — Thin declarative layer (`Main.qml`, `MenuScene.qml`, `PlayScene.qml`, `BoardView.qml`, `BlockCell.qml`, `PiecePreview.qml`, `StatusOverlay.qml`, `Theme.qml`).
- **Tests (`tests/`)** — `QTest` suite verifying core mechanics.
- **Tutorial (`docs/`)** — Step-by-step developer guide written in **QDoc** (`.qdoc` / `.qdocconf`).

## Coding Standards

- **C++:** [Qt C++ Coding Style](https://wiki.qt.io/Qt_Coding_Style) enforced via `.clang-format`, combined with modern C++17 practices (`const`-correctness, no exceptions/RTTI, zero compiler warnings).
- **QML:** [Qt/Felgo QML Coding Conventions](https://doc.qt.io/qt-6/qml-codingconventions.html) verified with `qmllint`.
- **Documentation:** QDoc comments (`/*! ... */`) on public C++ APIs plus the standalone `.qdoc` tutorial.

## Prerequisites

- **Felgo 4 SDK** (includes Qt 6 & CMake kits) — install to a path without spaces (e.g., `C:\Felgo`).
- **CMake 3.22+** and a C++17 compiler (e.g., Visual Studio 2022 MSVC or MinGW).
- **QDoc** (included with Qt/Felgo) to generate HTML documentation from `docs/kubedrop.qdocconf`.
