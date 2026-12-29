# Royal Checkers — Decision Log

Decisions from the roadmap review (2026-12-29). Items marked "default" were accepted without further comment.

## Roadmap and process

- **Engine-first order (default).** Keep the phase order; no board UI work beyond the Step 1.1 window until the rules engine is complete and tested. First playable local game remains the end of Step 3.3.
- **Early packaging smoke test (default).** Step 1.2 copies the built `.app` outside the build tree and launches it. Final icon, metadata, DMG, and signing/notarization stay in Phase 6.
- **Persistence timing (default).** Save/load stays after the human-vs-AI flow so the first schema already covers mode, AI settings, and undo/redo semantics.
- **Step structure.** Original Steps 1.1 and 1.2 are merged because the existing CMake scaffold already wires CTest and GoogleTest. Step 2.5 is split into 2.5 (progression and wins), 2.6 (draws), and 2.7 (old 2.6). Step 4.2 is split into 4.2 (alpha-beta, ordering, evaluation) and 4.3 (iterative deepening, difficulty levels); old 4.3–4.4 become 4.4–4.5. Step 5.4 is split into 5.4 (menus, dialogs, game-over presentation) and 5.5 (visual polish, accessibility).
- **Verification fixes.** Step 2.2 now explicitly includes crowning on an ordinary move; Step 3.3 includes UI Undo/Redo; load-while-thinking moved from Step 4.5 to Step 5.1 because persistence does not exist yet in Phase 4.
- **Git and CI (default).** Initialize git now and commit per completed step. Add a macOS CI workflow (configure, build, ctest) once a remote exists; no CI requirement before then.

## Product behavior

- **Human-vs-AI undo/redo (default).** Undo rolls back the last AI turn and the preceding human turn as a pair and returns control to the human. Redo replays the recorded pair (including the recorded AI move) without starting a new search. Undo while the AI is thinking cancels the search, discards its result, and rolls back the human's move. Local two-player undo/redo remains one complete turn per action.
- **Default side and orientation (default).** In human-vs-AI games the human plays Black (first mover) by default. The board is drawn from the human's perspective, with their pieces at the bottom: classic orientation (Red bottom) when the human plays Red, flipped when they play Black. Local two-player games use the classic orientation (Black top, Red bottom). Side and difficulty are chosen before a human-vs-AI game starts and stay fixed for that game; changing them requires a new game.
- **Save/load model (default).** One managed save slot at `~/Library/Application Support/Royal Checkers/save.json`. "Save Game" overwrites it atomically; "Load/Resume" restores it. No file picker or user-selectable slots in v1, and no autosave after every turn. Settings and statistics are separate JSON files in the same directory.
- **AI search (default).** Deterministic node budgets per difficulty with iterative deepening; when the budget runs out, return the best move from the last completed iteration. No transposition table in v1. Easy uses shallow search and basic evaluation; Medium and Hard use alpha-beta, move ordering, positional evaluation, and larger budgets. Exact budgets are tuned and documented in Step 4.3.
- **Statistics (default).** vs Computer: games, wins, losses, draws from the human's perspective, broken down by difficulty. Local: games, Red wins, Black wins, draws. Overall totals combine both. No streaks or per-name statistics in v1. Restarting an unfinished game is not recorded; a finished game is recorded exactly once.
- **Assets (chosen).** Images, icons, and sounds are CC0 or equivalently permissive, committed under `assets/`, with source and license recorded in `assets/ATTRIBUTION.md`. No unlicensed third-party assets.

## Technical choices

- **License and identity (chosen).** MIT license confirmed (`LICENSE`); README corrected to match. macOS bundle identifier: `com.qsrahman.royalcheckers`. Display name: Royal Checkers; executable: `RoyalCheckers`; user-data directory: `Royal Checkers`.
- **JSON (default).** `nlohmann/json` pinned via CMake FetchContent, same pattern as GoogleTest.
- **UI testing (default).** Interaction logic that need not depend on wxWidgets (selection state, click resolution, AI-turn gating) lives in small wx-free helpers tested with GoogleTest. Rendering and end-to-end interaction are verified manually; no GUI automation in v1.
- **Board conventions (Step 2.1).** `Square{row, col}` uses row 0 as the top row (Black's back rank) and row 7 as the bottom row (Red's back rank); column 0 is the left column in the classic orientation. Playable dark squares have `row + col` odd, giving 32 playable squares. Black starts at the top and will move toward increasing rows; Red starts at the bottom and will move toward decreasing rows. `Board::startingPosition()` builds the standard setup with 12 men per side; a default-constructed `Board` is empty. Pieces live in a fixed 64-element array of `std::optional<Piece>`; state is queried with `pieceAt` and changed with `setPiece`/`clearSquare`.
- **Ordinary moves (Step 2.2).** `rules.h` defines `Move{from, to}` and pure functions `generateOrdinaryMoves`, `isOrdinaryMoveValid`, and `applyOrdinaryMove`. "Ordinary" means non-capturing; captures and mandatory-capture filtering arrive in later steps, so these functions are not yet the full legal-move API. `applyOrdinaryMove` returns a new `Board`, leaves its input unchanged, and crowns a man reaching row 7 (Black) or row 0 (Red).
- **Packaging smoke test (Step 1.2).** A copied `.app` launches from a temporary directory on the development machine. The binary still resolves Homebrew wxWidgets through absolute `/opt/homebrew/opt/wxwidgets/lib` install names and an `/opt/homebrew/lib` rpath, so the bundle is not yet self-contained. Bundling the dylibs under `Contents/Frameworks` with rewritten install names/rpaths and code signing is deferred to Step 6.1.
- **Decision tracking.** This file records product and implementation choices. `PLAN.md` holds the step sequence and the SPECS §12 acceptance-criteria traceability table.
