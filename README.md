# Royal Checkers

A classic American/English Checkers desktop game for macOS, built with C++17 and wxWidgets.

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
- GoogleTest for tests (configured by the project build).
- A package manager such as Homebrew is a convenient way to install local development dependencies.

Example dependency installation with Homebrew:

```sh
brew install cmake wxwidgets
```

The exact wxWidgets discovery settings may depend on the Homebrew installation and CMake configuration.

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

Launch the application from the build output location determined by the active CMake generator and target configuration.

## Packaging

The release build should create:

1. `RoyalCheckers.app` — macOS application bundle.
2. `RoyalCheckers.dmg` — disk image containing the application.

Packaging details and signing/notarization status must be documented by the release workflow. Signing and notarization require appropriate Apple developer credentials; a generated DMG must not be described as notarized unless notarization has actually succeeded.

## Project structure

```text
src/
├── main.cpp
├── game/       # Rules and authoritative game state
├── ai/         # Minimax search and evaluation
├── ui/         # wxWidgets interface
└── storage/    # Save files, settings, and statistics
tests/          # Engine, AI, and persistence tests
assets/         # Images and sound effects
```

Keep the architecture compact. Add files only when they establish a useful responsibility boundary.

## Development

Work through `PLAN.md` one step at a time. Read `AGENTS.md` for coding, architecture, testing, and workflow constraints.

The game engine must remain independent of wxWidgets. All legal moves—including AI moves—must come from the same authoritative rules implementation.

## License

MIT — see [LICENSE](LICENSE).
