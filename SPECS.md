# Royal Checkers — Specification

## 1. Overview

Royal Checkers is a native macOS desktop implementation of standard American/English Checkers. It supports local two-player games and human-versus-computer games. The first release prioritizes correct rules, a responsive interface, reliable persistence, and a maintainable codebase.

## 2. Product goals

- Implement standard American/English Checkers on an 8×8 board.
- Provide a polished, classic checkerboard presentation.
- Support local two-player and player-versus-AI play.
- Keep the game rules and AI independent of wxWidgets.
- Make all rule-critical behavior deterministic and unit-testable.
- Build and package the application on macOS as both an `.app` bundle and a `.dmg`.

### Out of scope for the first release

- Online multiplayer.
- International Draughts and other variants.
- Puzzle mode.
- Clocks and timed games.
- User accounts, cloud synchronization, and network services.
- Windows and Linux release packaging (avoid blocking future portability).

## 3. Technology and constraints

- Language: C++17.
- GUI: wxWidgets 3.2 or later.
- Build system: CMake.
- Tests: GoogleTest, run through CTest.
- Platform: macOS first.
- Distribution: `.app` bundle and `.dmg`.
- Use standard C++ facilities where practical. Avoid non-portable dependencies in the game engine.
- The game engine must not include or depend on wxWidgets.
- Keep the project deliberately small. Do not introduce a framework, plugin system, entity-component system, or excessive layers for this game.

Dependency versions should be pinned or constrained reproducibly in the build configuration. Prefer CMake FetchContent for GoogleTest if that suits the chosen build setup; wxWidgets may be found through a package manager or an explicitly documented installation.

## 4. Rules: American/English Checkers

### 4.1 Board and starting position

- The board has 8 rows and 8 columns.
- Only the 32 dark squares are playable.
- Each side starts with 12 pieces on the dark squares of its three nearest rows.
- Black (or the first configured side) moves first. The chosen color convention must be consistent in the UI and tests.
- Pieces may occupy only playable dark squares.

### 4.2 Men and kings

- A man moves one square diagonally forward to an empty playable square.
- A man captures by jumping diagonally forward over one adjacent opposing piece into the empty square immediately beyond it.
- A king moves one square diagonally in either direction.
- A king captures by jumping one adjacent opposing piece in any diagonal direction into the empty square immediately beyond it.
- Kings are short-range: they do not fly across multiple squares.
- A man reaching the opponent's back rank is crowned and becomes a king.

### 4.3 Mandatory captures and multiple jumps

- If at least one capture is available to the side to move, a non-capturing move is illegal.
- A capture sequence must continue while the same piece has another legal capture.
- The player selects the first jump; after a jump, the game must constrain continuation to that same piece until the sequence ends.
- A turn containing multiple jumps is one complete turn for turn switching, history, undo, and persistence.
- Captured pieces are removed from the board as the sequence is applied. The move representation must retain enough information to reverse the entire turn.
- Do not allow a player to stop a multi-jump sequence early.

### 4.4 Promotion during a capture sequence

In American/English Checkers, when a man reaches the king row during a capture sequence, the turn ends immediately. It does not continue capturing as a newly crowned king during that same turn. Implement and test this explicitly.

### 4.5 Winning and draws

A player wins when the opponent:
- Has no remaining pieces; or
- Has no legal move on their turn.

Draw handling for this project:
- Threefold repetition: the same position occurring three times, with side to move included in the position identity.
- Forty-move rule: a draw after 40 consecutive moves by each player without a capture or kinging (80 individual player moves), according to the selected project rule.
- Reset the no-progress counter after any capture or promotion.
- Do not declare a draw while a forced capture sequence is still in progress.
- Keep draw counters and repetition history consistent through undo, redo, save, and load.

The 40-move rule is an explicit product requirement for this implementation. If strict tournament-rule compatibility is later required, verify the exact rule wording against the governing rulebook before changing it.

## 5. Game behavior and modes

### 5.1 Local two-player

- Both players use the same computer and alternate turns.
- The interface identifies the player whose turn it is.
- Player names are editable and persisted as appropriate.

### 5.2 Player versus computer

- The human chooses a side or uses a documented default.
- The AI plays the opposing side.
- Difficulty can be selected before a game or changed only when safe to do so (prefer selection before starting).
- The board must not accept human moves while the AI is thinking.
- AI work runs off the UI thread.
- A result is applied only if it belongs to the current game and unchanged position.
- Cancel or invalidate outstanding work when a game is restarted, loaded, undone, or closed.

## 6. AI requirements

Use minimax with alpha-beta pruning and a deterministic position evaluator. Provide three difficulty levels with increasing search effort.

- Easy: shallow search and basic evaluation.
- Medium: deeper search with alpha-beta pruning and move ordering.
- Hard: deeper search, move ordering, and stronger evaluation. Iterative deepening and a transposition table may be added if they remain proportionate to the project.

Evaluation should consider, at minimum:
- Material (men and kings, with kings valued more highly).
- Piece advancement and promotion potential.
- Mobility and legal-move availability.
- Center control or positional activity, if useful.

Requirements:
- Search only legal moves generated by the game engine.
- Handle forced multi-jump turns as complete turns in the search tree.
- Detect terminal wins and draws.
- Use a clear, configurable node or time budget so Hard difficulty does not make the UI appear unresponsive.
- Support cancellation.
- Never mutate the live game state during search; search on a copied position or equivalent immutable snapshot.
- The AI must return a complete legal turn, including all jumps in a multi-capture.
- Difficulty levels must be meaningfully different and documented. Exact depth values are implementation choices and should be tuned with tests and practical timing.

## 7. Interface and UX

### 7.1 Main window

Use a classic visual style:
- Traditional wood-toned board and contrasting light/dark squares.
- Red and black pieces, with a clear crown indicator for kings.
- Board as the primary focus on the left.
- Sidebar on the right.

Sidebar content:
- Player names and side/color.
- Current turn and game status.
- Captured-piece counts or equivalent material summary.
- AI difficulty when playing against the computer.
- Move history.
- Game controls and statistics entry points.

### 7.2 Board interaction

- Click a piece to select it.
- Clearly distinguish selected pieces and legal destination squares.
- When capture is mandatory, make the forced-capture state apparent.
- During a multi-jump, indicate the piece that must continue and show only its legal continuation squares.
- Reject illegal clicks without changing the position.
- Provide accessible visual differentiation beyond color alone where practical.
- Resize the board cleanly while preserving square proportions.

### 7.3 Controls

Provide:
- New Game.
- Restart Game.
- Undo and Redo.
- Save Game and Load/Resume.
- Move history.
- Settings for sound and player names.
- Game statistics.

Undo/redo semantics:
- In local two-player mode, undo/redo one complete turn at a time.
- In human-versus-AI mode, undo should normally roll back the most recent AI turn and the preceding human turn as a pair, returning control to the human. Redo reapplies that pair. If the user chooses a different explicit policy during implementation, document it and keep it consistent.
- Never expose a partially completed multi-jump as a completed turn in history or undo.

### 7.4 Sound

- Provide subtle move, capture, promotion, and game-end sounds.
- Provide mute and volume controls.
- Sound must be optional and must not be required for feedback.

### 7.5 Statistics

Track at least:
- Games played.
- Wins, losses, and draws.
- Results by mode and, for AI games, difficulty.
- Optional streaks if easy to maintain.

Statistics must update once per completed game, not repeatedly when a result screen is reopened. Define whether restarting an unfinished game affects statistics (default: it does not).

## 8. Persistence

Support saving and resuming games and retaining statistics/settings.

Persist enough information to restore a game correctly:
- Board position and piece types.
- Side to move.
- Current game mode and player names.
- AI side and difficulty, where applicable.
- Move history needed for undo/redo.
- No-progress counter.
- Position repetition counts/history.
- Game status and any other rule state.
- Schema version.

Use a documented, human-readable format such as JSON. Choose and document a small JSON library or a minimal implementation; do not hand-roll a complex parser. Validate loaded data and reject malformed or unsupported files without crashing. Save atomically (write a temporary file, then replace the destination). Do not persist an in-progress AI search.

## 9. Architecture

Use four logical areas, with a small number of focused classes and files.

### Game engine

Owns the rules and authoritative game state:
- Board and piece representation.
- Legal move generation.
- Mandatory capture and multi-jump handling.
- Promotion, turn progression, win and draw detection.
- Move application and reversal.
- Position identity for repetition detection.

The engine must be independent of wxWidgets and should not perform file I/O or rendering.

### AI engine

- Consumes a game-position snapshot and returns a legal complete turn.
- Uses the game engine's move generation and rules.
- Supports difficulty, cancellation, and bounded search.
- Does not depend on wxWidgets.

### UI

- wxWidgets main frame, board panel, and dialogs/settings.
- Converts user input into engine requests.
- Renders the current state and legal-move hints.
- Dispatches AI work and applies results on the UI thread only.

### Storage

- Serializes/deserializes game state, history, settings, and statistics.
- Owns file-format validation and atomic writes.
- Does not own game rules.

Suggested dependency direction:

```text
             wxWidgets UI
             /          \
       Game Engine     Storage
             ^
             |
          AI Engine
```

The UI coordinates the components. The engine must not call into UI or storage. AI depends on engine types and legal move generation. Storage translates between persisted data and engine/application state.

## 10. Suggested project layout

Keep this layout as a starting point, not a mandate to create a file for every small type.

```text
royal-checkers/
├── CMakeLists.txt
├── README.md
├── SPECS.md
├── PLAN.md
├── AGENTS.md
├── src/
│   ├── main.cpp
│   ├── game/
│   │   ├── board.h
│   │   ├── board.cpp
│   │   ├── rules.h
│   │   ├── rules.cpp
│   │   ├── game.h
│   │   └── game.cpp
│   ├── ai/
│   │   ├── ai.h
│   │   └── ai.cpp
│   ├── ui/
│   │   ├── main_frame.h
│   │   ├── main_frame.cpp
│   │   ├── board_panel.h
│   │   ├── board_panel.cpp
│   │   └── dialogs.h/.cpp
│   └── storage/
│       ├── persistence.h
│       └── persistence.cpp
├── tests/
│   ├── CMakeLists.txt
│   ├── game_tests.cpp
│   ├── ai_tests.cpp
│   └── persistence_tests.cpp
└── assets/
    ├── images/
    └── sounds/
```

Add files only when they provide a useful boundary. It is acceptable to combine small related types in an existing file.

## 11. Quality requirements

- Compile as C++17 with useful warnings enabled.
- Keep warnings visible; do not silence warnings wholesale.
- Use RAII and standard containers; avoid manual resource ownership where possible.
- Use `const` correctness and clear names.
- Avoid global mutable game state.
- Keep UI event handlers short; delegate rules to the engine.
- No game-rule logic in drawing code.
- No wxWidgets types in engine or AI public interfaces.
- No unnecessary abstraction, inheritance, or generic frameworks.
- Unit-test rules and state transitions thoroughly.
- Test save/load round trips and malformed input.
- Ensure the application remains responsive during AI search.
- Handle shutdown and worker cancellation safely.

## 12. Acceptance criteria

The first release is acceptable when:

1. A standard starting position is displayed correctly.
2. Only dark squares are playable.
3. All standard American/English moves and captures are enforced.
4. Captures are mandatory and multi-jumps cannot be abandoned.
5. Promotion and promotion-during-capture behavior are correct.
6. Wins and the specified draw conditions are detected.
7. Local two-player games work from start to finish.
8. All three AI levels produce legal moves and remain responsive.
9. AI cancellation and stale-result protection work.
10. Undo/redo correctly handles complete turns and multi-jumps.
11. Save/load restores the game and its rule state.
12. Move history, names, sound settings, and statistics work.
13. The project builds and tests on the supported macOS development setup.
14. A launchable `.app` and a `.dmg` can be produced.

## 13. Open implementation choices

The coding agent may choose sensible details where this specification intentionally leaves room, including board-coordinate encoding, exact AI search depths, JSON library, sound playback mechanism, and visual asset implementation. Record meaningful decisions in code or project documentation. Do not change the rules or scope without asking.
