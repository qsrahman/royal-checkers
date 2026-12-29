# Royal Checkers

A classic American/English Checkers desktop game for macOS, built with C++17 and wxWidgets.

## Status

Early development. Steps 1.1–3.3 and 4.1–4.5 are complete: the project builds, launches from a copied `.app` bundle, and has a headless test suite covering the board model, standard starting position, ordinary diagonal moves with crowning, mandatory captures, complete multi-jump turns including promotion ending a capture sequence, turn progression, wins by no pieces or no legal move, draws by threefold repetition or the 40-move no-progress rule, and complete-turn undo/redo with move history. The main window renders the board and accepts moves for both sides with legal-move highlighting, mandatory captures, and multi-jump continuation. Complete local two-player games and games against the computer (choose side and difficulty in New Game; Undo/Redo take back the human turn and the computer's reply together) are playable with editable player names, turn status, captured counts, a two-column move history, Undo/Redo, New Game, and Restart, plus a Game menu with keyboard shortcuts, last-move highlighting, optional square numbers, move animation, and a game-over dialog that states the reason. Alpha-beta search with iterative deepening and Easy/Medium/Hard levels runs on a background thread, and you can play against it at three difficulty levels. Persistence, settings, and statistics are not implemented yet. See [PLAN.md](PLAN.md) for progress and [DECISIONS.md](DECISIONS.md) for recorded decisions.

## Features

Planned first-release features:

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

The current development build is not yet self-contained: it links Homebrew wxWidgets dylibs by absolute path. Bundling the runtime libraries into the `.app` is part of Step 6.1.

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
