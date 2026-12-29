# Royal Checkers

A classic American/English Checkers desktop game for macOS, built with C++17 and wxWidgets.

## Status

Early development. Steps 1.1–5.5 are complete: Royal Checkers is playable and feature-complete except for release packaging (Phase 6: a self-contained `.app`, icon, and `.dmg`). It plays standard American/English Checkers for two people or against the computer at Easy, Medium, and Hard, with undo/redo, move history, save and load of one game, statistics, and sound settings, and a headless test suite (`ctest`) covering the rules, AI, and persistence. The board can be played with the mouse or the keyboard (see Controls). See [PLAN.md](PLAN.md) for progress and [DECISIONS.md](DECISIONS.md) for recorded decisions.

## Controls

- Mouse: click a piece, then a highlighted square. A multi-jump must be finished.
- Keyboard: Tab to the board, arrow keys move the focus cursor, Space or Return selects a piece and then its destination, Escape puts a chosen piece back.
- Menus: Game > New Game (Cmd+N), Restart (Cmd+R), Save Game (Cmd+S), Load Saved Game (Cmd+O), Undo (Cmd+Z), Redo (Cmd+Shift+Z), Statistics (Cmd+I), Settings (Cmd+,); View > Show Square Numbers.

## Features

First-release features:

- Local two-player games.
- Human versus computer with Easy, Medium, and Hard difficulty.
- Standard American/English Checkers rules.
- Mandatory captures and multi-jump turns.
- Undo/redo and move history.
- Legal-move highlighting.
- Save and resume.
- Custom player names.
- Optional sound effects.
- Game statistics.
- macOS `.app` and `.dmg` packaging.

See [SPECS.md](SPECS.md) for the complete requirements, [PLAN.md](PLAN.md) for the implementation sequence, and [DECISIONS.md](DECISIONS.md) for recorded product and technical decisions.

## Requirements

- macOS development environment.
- C++17-capable compiler (Apple Clang or another supported compiler).
- CMake 3.20 or later.
- wxWidgets 3.2 or later.
- nlohmann/json 3.12.0 for save files (header-only; pinned by hash and fetched by CMake at configure time, so the first configure needs network access).
- GoogleTest for tests (pinned and fetched by CMake at configure time; the first configure needs network access).
- A package manager such as Homebrew is a convenient way to install local development dependencies.

Example dependency installation with Homebrew:

```sh
brew install cmake wxwidgets
```

The exact wxWidgets discovery settings may depend on the Homebrew installation and CMake configuration. The current build has been verified with CMake 4.5.2 and Homebrew wxWidgets 3.4.0 on Apple Clang.

## Build

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

Run tests:

```sh
ctest --test-dir build --output-on-failure
```

Verify the Release/`NDEBUG` build and tests as well:

```sh
cmake --preset release
cmake --build --preset release --parallel
ctest --preset release --output-on-failure
```

The `debug` preset points at `build/` and the `release` preset points at `build-release/`; the same presets work with `cmake --build --preset debug` and `ctest --preset debug`.

Launch the application:

```sh
open build/RoyalCheckers.app
```

## Packaging

The release build should create:

1. `RoyalCheckers.app` — macOS application bundle.
2. `RoyalCheckers.dmg` — disk image containing the application.

Packaging details and signing/notarization status must be documented by the release workflow. Signing and notarization require appropriate Apple developer credentials; a generated DMG must not be described as notarized unless notarization has actually succeeded.

### Building the self-contained app

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build --prefix dist
```

`dist/RoyalCheckers.app` contains the Homebrew wxWidgets libraries it needs (`Contents/Frameworks`, install names rewritten to `@executable_path`), the sounds and icon (`Contents/Resources`), and is signed ad hoc so it launches on Apple Silicon. It can be moved anywhere and runs without Homebrew installed. Check it with `otool -L dist/RoyalCheckers.app/Contents/MacOS/RoyalCheckers`: only system libraries and `@executable_path` entries should appear.

Limits: ad hoc signing is not Developer ID signing and the app is not notarized, so Gatekeeper warns on another Mac (right-click > Open the first time). The bundled libraries are built for the macOS release recorded as `ROYAL_CHECKERS_MIN_MACOS` (default 27.0, the Homebrew build used here), which is also written to `Info.plist`. The disk image is Step 6.2.

## Project structure

Planned layout (see SPECS.md §10):

```text
src/
├── main.cpp
├── game/       # Rules and authoritative game state
├── ai/         # Minimax search and evaluation
├── ui/         # wxWidgets interface
└── storage/    # Save files, settings, and statistics
tests/          # Smoke, engine, AI, and persistence tests
assets/         # CC0/permissively licensed images and sounds, with attribution
```

Keep the architecture compact. Add files only when they establish a useful responsibility boundary.

## Development

Work through `PLAN.md` one step at a time. Read `AGENTS.md` for coding, architecture, testing, and workflow constraints. Record new product or technical choices in `DECISIONS.md`.

The game engine must remain independent of wxWidgets. All legal moves—including AI moves—must come from the same authoritative rules implementation.

## License

MIT — see [LICENSE](LICENSE).
