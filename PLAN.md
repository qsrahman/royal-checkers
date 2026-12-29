# Royal Checkers — Implementation Plan

Implement in reviewable increments. Each step should leave the project buildable and tests passing. Avoid combining unrelated features into a single large change.

Decisions taken during the roadmap review are recorded in `DECISIONS.md`. The phase order is unchanged; step boundaries were adjusted where noted there.

**Status:** Steps 1.1–3.3, 4.1–4.5, 5.1–5.5, and 6.1–6.3 complete (all phases done), plus a UI/UX pass pulled forward from Steps 5.4–5.5. All 14 SPECS §12 criteria are met; no remote repository or CI exists, so the CI item of 6.3 is not applicable.

## Phase 1 — Project foundation

### Step 1.1: Repository, build skeleton, and test infrastructure (complete)
- Initialize git and ignore build output.
- CMake project using C++17, wxWidgets 3.2+, and GoogleTest pinned via FetchContent with a URL hash.
- Add the application entry point and a minimal wxWidgets window.
- Add compiler warnings, CTest, and a small passing headless test target.
- Use bundle identifier `com.qsrahman.royalcheckers`.
- Document macOS prerequisites, build commands, and the MIT license in README.

**Verify:** Configure, build, launch the empty window, and run `ctest` without launching the GUI.

### Step 1.2: Packaging smoke test (complete)
- Copy the built `RoyalCheckers.app` outside the build directory and launch it.
- Fix any rpath/dylib issues with the Homebrew wxWidgets libraries now.
- Leave the final icon, complete metadata, DMG, and signing/notarization in Phase 6.

**Verify:** Move the `.app` to a temporary directory and launch it.

**Result:** The copied bundle launches. It still links Homebrew wxWidgets dylibs by absolute path; making the bundle self-contained is part of Step 6.1.

## Phase 2 — Game engine

### Step 2.1: Board and pieces (complete)
- Define sides, piece types, squares, and board state.
- Initialize the standard 8×8 starting position.
- Define a consistent coordinate convention and playable-square check.

**Verify:** Test initial piece counts, locations, playable squares, and board bounds.

### Step 2.2: Ordinary legal moves (complete)
- Generate one-step diagonal moves for men and kings.
- Respect forward-only movement for men and bidirectional movement for kings.
- Apply and validate ordinary moves.
- Crown a man that reaches the opponent's back rank.

**Verify:** Test each direction, blocked destinations, occupied squares, invalid coordinates, and promotion on an ordinary move.

### Step 2.3: Captures and mandatory capture (complete)
- Generate jumps for men and kings.
- Remove the captured piece when applying a capture.
- If any capture exists, exclude all ordinary moves.

**Verify:** Test legal/illegal jumps, both king directions, and mandatory capture globally.

### Step 2.4: Multi-jump turns (complete)
- Generate complete capture sequences for a selected piece.
- Keep the same piece moving until no continuation exists.
- Represent a complete turn as one move record and history/undo unit.
- Stop the turn immediately if a man reaches the king row during a capture sequence.

**Verify:** Test branching capture sequences, forced continuation, capture removal, and promotion ending the turn.

### Step 2.5: Game progression and wins (complete)
- Add side-to-move handling.
- Detect win by no pieces and win by no legal moves.

**Verify:** Test turn changes and both win conditions.

### Step 2.6: Draw rules (complete)
- Add position identity, including side to move.
- Track threefold repetition.
- Add the 40-move-per-player no-progress rule (80 player moves) and reset it after a capture or promotion.
- Never declare a draw in the middle of a forced capture sequence.

**Verify:** Test repetition, side-to-move sensitivity of position identity, the no-progress threshold, and both counter resets.

### Step 2.7: Undo, redo, and move history (complete)
- Store enough data to reverse and replay a complete turn.
- Restore captures, promotion, counters, repetition state, status, and side to move.
- Expose a compact move-history representation for the UI.

**Verify:** Apply/undo and apply/undo/redo round trips, including multi-jumps, promotion, draw counters, and terminal states.

**Milestone:** The complete rules engine works in tests without wxWidgets.

## Phase 3 — Basic graphical game

### Step 3.1: Main window and board rendering (complete)
- Create the main frame and board panel.
- Draw an 8×8 board with only 32 playable dark squares.
- Draw men and kings in the classic visual style.
- Keep board geometry correct when the window resizes.
- Use the classic orientation (Black top, Red bottom) for local play.

**Verify:** Launch and inspect the initial board at multiple window sizes.

### Step 3.2: Selection and legal-move feedback (complete)
- Handle mouse selection and destination clicks.
- Highlight the selected piece and legal destinations.
- Show mandatory captures and forced multi-jump continuation.
- Distinguish states beyond color alone where practical.
- Ignore invalid actions without mutating game state.

**Verify:** Play legal and illegal move scenarios manually and cover selection logic with wx-free unit tests where practical.

### Step 3.3: Sidebar, local two-player, and undo/redo (complete)
- Add editable player names, side-to-move status, captured-piece summary, and move history.
- Add New Game, Restart, and Undo/Redo controls using complete-turn semantics.
- Complete local two-player games through win/draw.

**Verify:** Play full games to win and draw, exercise undo/redo including multi-jumps and promotion, and confirm the UI always reflects engine state.

**Milestone:** A complete local two-player game is playable, including undo/redo.

## Phase 4 — AI opponent

### Step 4.1: AI search baseline (complete)
- Implement minimax over complete legal turns.
- Add terminal-state scoring and a basic material evaluator.
- Search on a copied position, never the live game state.

**Verify:** AI returns legal moves for a set of known positions.

### Step 4.2: Alpha-beta, move ordering, and evaluation (complete)
- Add alpha-beta pruning and move ordering.
- Add positional evaluation: piece advancement and promotion potential, mobility, and center control.

**Verify:** Alpha-beta returns the same result as plain minimax on fixed positions; all moves are legal; search effort is reduced and bounded.

### Step 4.3: Iterative deepening and difficulty levels (complete)
- Add iterative deepening over a deterministic node budget; return the best move from the last completed iteration.
- Configure Easy (shallow search, basic evaluation), Medium, and Hard (deeper search, move ordering, positional evaluation) budgets.
- Document the budgets and evaluation differences.
- Do not add a transposition table in v1.

**Verify:** All levels return legal moves, budgets are distinct and bounded, and fixed positions/budgets produce deterministic results.

### Step 4.4: Background execution and cancellation (complete)
- Run search on a worker thread.
- Deliver results to the UI thread using wxWidgets-safe event/callback mechanisms.
- Add cancellation and a game-position/generation token.
- Invalidate results after restart, new game, undo, or shutdown.

**Verify:** UI remains responsive; cancelled or stale results are never applied; shutdown does not race with the worker.

**Result:** Verified headlessly (worker tests, also clean under ThreadSanitizer). The `MainFrame` wiring (event delivery, generation check, cancel on every game change, join on destruction) is in place but has no trigger until Step 4.5, so responsiveness with a live search is verified there.

### Step 4.5: Human-versus-AI flow (complete)
- Add side selection (default human plays Black) and difficulty selection before the game starts; keep both fixed for that game.
- Orient the board from the human's side (flipped when the human plays Black).
- Disable human board input while AI is thinking.
- Apply AI turns through the same game-state transition path as human turns.
- Undo/redo rolls back and reapplies the human turn and AI reply as a pair; redo replays the recorded pair without a new search.
- Undo while the AI is thinking cancels the search and rolls back the human move.

**Verify:** Play complete games at each difficulty and test restart, new game, and undo/redo while AI is thinking.

**Result:** Verified in the app: a move and the computer's slid reply, paired Undo/Redo, the New Game dialog (Red, Easy: computer opens, board unflipped, Undo disabled), computer name locked. Unit tests cover the pair undo/redo rules. Not exercised by hand: undo/restart while a search is running (Hard is too quick to catch with UI automation; covered by the worker and generation-token tests), a game played to the end, and the game-over dialog after a computer move.

**Milestone:** Human-versus-AI is fully playable.

## Phase 5 — Persistence and supporting features

### Step 5.1: Save and load (complete)
- Pin `nlohmann/json` via FetchContent and document the dependency.
- Define a versioned save schema.
- Persist position, side to move, mode, names, AI side/difficulty, history, redo data, draw state, and status.
- Use a single managed save slot in Application Support, validated before use and written atomically.
- Reject malformed, incomplete, and unsupported save files without modifying the active game.
- Invalidate any in-progress AI search when loading.

**Verify:** Round-trip normal, capture, multi-jump, promotion, draw-relevant, and human-vs-AI states. Test malformed, incomplete, and unsupported-version files, and loading while the AI is thinking.

### Step 5.2: Settings and sound (complete)
- Commit CC0/permissively licensed move, capture, promotion, and game-end sounds under `assets/` with attribution.
- Add mute and volume settings.
- Persist settings as JSON in Application Support.

**Verify:** Sound can be disabled and volume changes take effect without affecting gameplay; every asset's source and license is recorded.

### Step 5.3: Statistics (complete)
- Track vs-AI games, wins, losses, and draws by difficulty from the human perspective; local games, Red wins, Black wins, and draws; and overall totals.
- Record a finished game exactly once; do not record restarts of unfinished games.
- Persist and validate statistics JSON.

**Verify:** Test each mode and result; restarting or reopening a finished result does not double-count; corrupt statistics files do not crash or replace the file silently.

### Step 5.4: Menus, dialogs, and game-over presentation (complete)
- Complete menu actions and dialogs: New Game, Restart, Undo, Redo, Save Game, Load/Resume, Settings, Statistics.
- Present clear game-over and draw messages, including the reason.
- Add keyboard shortcuts and clear error messages for failed loads/saves.

**Verify:** Walk through every menu action, game-end state, and error scenario manually.

### Step 5.5: Visual polish and accessibility (complete)
- Improve board/piece visuals and add subtle animations.
- Review resizing, keyboard navigation, and visual distinction beyond color alone.

**Verify:** Run through all SPECS §12 acceptance criteria manually and through automated tests.

## Phase 6 — Release

### Step 6.1: macOS application bundle (complete)
- Configure bundle metadata, icon (licensed and attributed), version, and resource locations.
- Ensure runtime dependencies and assets are available in the bundle: copy the Homebrew wxWidgets dylibs into the bundle and rewrite install names/rpaths as needed.
- Test launching outside the build directory.

**Verify:** Move the `.app` to another directory and launch it.

### Step 6.2: DMG packaging (complete)
- Create a DMG containing the application and clear installation instructions.
- Document optional signing and notarization steps; do not claim notarization unless performed with valid credentials.

**Verify:** Mount the DMG, copy the app to Applications, and launch it.

### Step 6.3: Release validation (complete)
- Perform a clean configure/build/test.
- Check save-file compatibility and fresh-install behavior.
- Record build and packaging instructions in README.
- If a remote repository and CI exist, run the macOS build/test workflow on a clean runner.

**Verify:** A clean macOS environment can follow the documented steps to build, test, and package the game.

## Acceptance criteria traceability

| SPECS §12 criterion | Steps |
| --- | --- |
| 1. Starting position displayed correctly | 3.1 |
| 2. Only dark squares playable | 2.1, 3.2 |
| 3. All standard moves and captures enforced | 2.2–2.4 |
| 4. Mandatory captures; multi-jumps cannot be abandoned | 2.3, 2.4, 3.2 |
| 5. Promotion and promotion-during-capture behavior | 2.2, 2.4 |
| 6. Wins and specified draw conditions detected | 2.5, 2.6 |
| 7. Local two-player works start to finish | 3.3 |
| 8. All three AI levels legal and responsive | 4.3, 4.4, 4.5 |
| 9. AI cancellation and stale-result protection | 4.4, 4.5 |
| 10. Undo/redo for complete turns and multi-jumps | 2.7, 3.3, 4.5 |
| 11. Save/load restores game and rule state | 5.1 |
| 12. Move history, names, sound settings, statistics | 2.7, 3.3, 5.2, 5.3 |
| 13. Builds and tests on supported macOS setup | 1.1, 6.3 |
| 14. Launchable `.app` and `.dmg` can be produced | 1.2, 6.1, 6.2 |

## Working rules

- Complete and review one step before beginning the next.
- Keep the application buildable throughout development.
- Add tests alongside each engine feature, not at the end.
- Do not start AI until legal complete-turn generation is reliable.
- Do not start persistence until the state model and history semantics are stable.
- If a design change affects rules, save compatibility, or undo semantics, update `SPECS.md` and tests before implementation.
- Record product and implementation decisions in `DECISIONS.md`.
