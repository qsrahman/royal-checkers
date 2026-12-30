# Royal Checkers

A classic American/English Checkers desktop game for macOS, built with C++17 and wxWidgets.

![Royal Checkers: a game against the computer, with a capture required](docs/screenshot.png)

## Status

Complete for the first release (the current version is set in `CMakeLists.txt`). Royal Checkers plays standard American/English Checkers for two people or against the computer at Easy, Medium, and Hard, with undo/redo, move history, save and load of one game, statistics, and sound settings. It builds into a self-contained `.app` and a `.dmg` (not notarized; see Packaging), and a headless test suite (`ctest`) covers the rules, AI, and persistence. The board can be played with the mouse or the keyboard (see Controls). See [DECISIONS.md](DECISIONS.md) for recorded decisions.

## Controls

- Mouse: click a piece, then a highlighted square. A multi-jump must be finished.
- Keyboard: Tab to the board, arrow keys move the focus cursor between playable squares (left and right along the row, up and down a row), Space or Return selects a piece and then its destination, Escape puts a chosen piece back.
- Menus: Game > New Game (Cmd+N), Restart (Cmd+R), Save Game (Cmd+S), Load Saved Game (Cmd+O), Undo (Cmd+Z), Redo (Cmd+Shift+Z), Statistics (Cmd+I), Settings (Cmd+,); View > Show Square Numbers; Help > About (in the Royal Checkers menu on macOS).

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

See [SPECS.md](SPECS.md) for the complete requirements and [DECISIONS.md](DECISIONS.md) for recorded product and technical decisions.

## Requirements

- macOS development environment.
- Xcode or the Xcode Command Line Tools (`xcode-select --install`): Apple Clang, plus the macOS SDK and `codesign`/`hdiutil` used for packaging. Another C++17 compiler works for the engine, not for the macOS app.
- CMake 3.20 or later.
- wxWidgets 3.2 or later, for the application only (`-DROYAL_CHECKERS_BUILD_APP=OFF` builds and tests the engine, AI, and storage without it).
- nlohmann/json 3.12.0 for save files (header-only; pinned by hash and fetched by CMake at configure time, so the first configure needs network access).
- GoogleTest for tests (pinned and fetched by CMake at configure time; the first configure needs network access).
- A package manager such as Homebrew is a convenient way to install local development dependencies.

Example dependency installation with Homebrew:

```sh
brew install cmake wxwidgets
```

The exact wxWidgets discovery settings may depend on the Homebrew installation and CMake configuration. The current build has been verified with CMake 4.5.2 and Homebrew wxWidgets 3.4.0 on Apple Clang.

## Build

From the repository root (without `-DCMAKE_BUILD_TYPE`, a single-configuration build defaults to Release so the computer opponent runs at full speed):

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

The release build creates:

1. `RoyalCheckers.app` — macOS application bundle (below).
2. `RoyalCheckers.dmg` — disk image containing the application, a shortcut to `/Applications`, and a short `How to install.txt`.

Both are signed only ad hoc and are **not notarized**. Notarization needs an Apple Developer ID account and has not been performed; the steps are documented under "Signing and notarization" so that someone with credentials can do it.

### Building the self-contained app

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build --prefix dist
```

`dist/RoyalCheckers.app` contains the Homebrew wxWidgets libraries it needs (`Contents/Frameworks`, install names rewritten to `@executable_path`), the sounds and icon (`Contents/Resources`), and is signed ad hoc so it launches on Apple Silicon. It can be moved anywhere and runs without Homebrew installed. Check it with `otool -L dist/RoyalCheckers.app/Contents/MacOS/RoyalCheckers`: only system libraries and `@executable_path` entries should appear.

Limits: ad hoc signing is not Developer ID signing and the app is not notarized, so Gatekeeper warns on another Mac (right-click > Open the first time). The bundled libraries are built for the macOS release recorded as `ROYAL_CHECKERS_MIN_MACOS` (default 27.0, the Homebrew build used here), which is also written to `Info.plist`. See the next sections for the disk image and for signing.

### Building the disk image

```sh
tools/make_dmg.sh dist/RoyalCheckers.app RoyalCheckers.dmg
```

The script refuses an app that still links Homebrew libraries, copies the bundle with `ditto` (which keeps symlinks and the signature intact), adds the Applications shortcut and install notes, builds a compressed image with `hdiutil`, and verifies its checksum. To use it: open the `.dmg`, drag Royal Checkers onto Applications, eject, and open it from Applications (the first time, Control-click > Open because the app is not notarized). `hdiutil create` prints a deprecation notice on the newest macOS; it is kept because it also works on older releases.

### Signing and notarization (not performed)

Everything above works without an Apple account. To distribute without the Gatekeeper warning you need a paid Apple Developer ID. These steps are the standard Apple procedure and have **not** been run for this project, so treat them as a starting point, not a tested recipe:

1. Sign the bundled libraries, then the app, with your Developer ID and the hardened runtime, replacing the ad hoc signature:
   ```sh
   ID="Developer ID Application: Your Name (TEAMID)"
   for lib in dist/RoyalCheckers.app/Contents/Frameworks/*.dylib; do
       codesign --force --options runtime --timestamp --sign "$ID" "$lib"
   done
   codesign --force --options runtime --timestamp --sign "$ID" dist/RoyalCheckers.app
   codesign --verify --deep --strict --verbose=2 dist/RoyalCheckers.app
   ```
2. Build the disk image from the signed app (`tools/make_dmg.sh`) and sign it: `codesign --force --timestamp --sign "$ID" RoyalCheckers.dmg`.
3. Store notarization credentials once: `xcrun notarytool store-credentials royalcheckers --apple-id <your Apple ID> --team-id TEAMID` (it asks for an app-specific password).
4. Submit and wait: `xcrun notarytool submit RoyalCheckers.dmg --keychain-profile royalcheckers --wait`. If it fails, `xcrun notarytool log <submission-id> --keychain-profile royalcheckers` says why.
5. Staple the ticket and check: `xcrun stapler staple RoyalCheckers.dmg`, then `spctl --assess --type open --context context:primary-signature --verbose RoyalCheckers.dmg`.

Do not describe a disk image as notarized unless step 4 succeeded. The hardened runtime may need entitlements for wxWidgets in some setups; none were needed or tried here because this project is not signed with a Developer ID.


## Project structure

```text
src/
├── main.cpp
├── game/       # Rules and authoritative game state
├── ai/         # Minimax search and evaluation, background worker
├── ui/         # wxWidgets interface (the only code that uses wxWidgets)
└── storage/    # Save files, settings, and statistics
tests/          # Engine, AI, UI-logic, and persistence tests (tests/data: frozen save fixture)
assets/         # CC0 sounds and icon, with attribution
cmake/          # Info.plist template for the app bundle
tools/          # Regenerate sounds and icon; build the disk image
```

Keep the architecture compact. Add files only when they establish a useful responsibility boundary.

## Development

Read `AGENTS.md` for coding, architecture, testing, and workflow constraints. Record new product or technical choices in `DECISIONS.md`.

The game engine must remain independent of wxWidgets. All legal moves—including AI moves—must come from the same authoritative rules implementation.

## License

MIT — see [LICENSE](LICENSE).
