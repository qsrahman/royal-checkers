# Agent Instructions — Royal Checkers

## Mission

Implement Royal Checkers according to `SPECS.md`, `PLAN.md`, and the recorded decisions in `DECISIONS.md`. Work incrementally, preserve the agreed scope, and favor correctness and simplicity over abstraction. Record new product or implementation decisions in `DECISIONS.md`.

## Before changing code

1. Read `SPECS.md` and the relevant phase/step in `PLAN.md`.
2. Inspect the existing code and tests before proposing structural changes.
3. Identify the smallest coherent implementation step.
4. State assumptions when a requirement is genuinely underspecified. Do not silently change game rules.

## Technology constraints

- C++17 only; do not require C++20 or compiler extensions.
- wxWidgets is for the desktop UI only.
- Use CMake and CTest.
- Use GoogleTest for unit tests.
- Target macOS first, while keeping the game engine portable.
- Use RAII, standard containers, clear ownership, and `const` correctness.
- Avoid global mutable state and unnecessary third-party dependencies.

## Architecture rules

Maintain these boundaries:

- `game`: authoritative board state, legal move generation, rules, turn progression, terminal-state and draw detection, undo/redo data.
- `ai`: search and evaluation; depends on game types/rules, not wxWidgets.
- `ui`: wxWidgets windows, drawing, input, and presentation; calls the engine rather than implementing rules.
- `storage`: serialization, validation, settings, statistics, and file operations; does not implement game rules.

Do not add layers or classes without a concrete need. A small number of cohesive files is preferred. Do not split every enum, struct, or helper into its own file. Avoid premature interfaces, factories, service locators, plugin systems, and generic frameworks.

The engine and AI public interfaces must not expose wxWidgets types. UI event handlers should remain short and delegate to the appropriate component.

## Game-rule correctness

Implement standard American/English Checkers exactly as specified:

- 8×8 board; only dark squares playable; 12 men per side initially.
- Men move and capture forward only.
- Kings move and capture one square/jump in either direction; kings are not flying kings.
- Captures are mandatory.
- A multi-jump is one complete turn and must continue with the same piece while a continuation exists.
- If a man reaches the king row during a capture sequence, the turn ends immediately; it does not continue as a king.
- A player loses when they have no pieces or no legal move.
- Draw requirements are threefold repetition (including side to move) and the specified 40-move-per-player no-progress rule.
- A capture or promotion resets the no-progress counter.

Never duplicate or approximate legal-move logic in the UI or AI. All consumers must use the engine's authoritative rules.

## State, history, and persistence

- Treat a complete turn, including all jumps, as the unit of history and undo.
- Undo must restore every relevant field: board, side to move, counters, repetition data, and status.
- Redo must reproduce the same resulting state.
- Save data must include a schema version and be validated before use.
- Use atomic save writes where possible.
- Handle malformed, incomplete, and unsupported save files without crashing or partially replacing the active game.
- Do not serialize transient worker-thread state.

## AI and concurrency

- AI searches a snapshot/copy; it must not mutate the live game.
- Search only engine-generated legal complete turns.
- Use minimax with alpha-beta pruning and bounded search effort.
- Provide Easy, Medium, and Hard levels with documented differences.
- Support cancellation.
- Never update wxWidgets controls from a worker thread. Deliver results to the UI thread through a thread-safe wxWidgets mechanism.
- Associate each request with a game generation/position token. Discard results if the game was restarted, loaded, undone, closed, or otherwise changed.
- Ensure worker shutdown and object lifetimes are safe. No detached worker threads.

## Code quality

- Use descriptive names and straightforward control flow.
- Prefer small functions with clear responsibilities, but do not fragment simple logic unnecessarily.
- Avoid macros except where required by platform/build APIs.
- Avoid clever templates and premature generalization.
- Do not suppress warnings wholesale or add unexplained compiler flags.
- Add comments for non-obvious rule behavior, invariants, and concurrency decisions—not line-by-line narration.
- Keep formatting consistent with nearby code.

## Testing requirements

Add or update tests with every behavior change.

Prioritize tests for:
- Initial board and playable-square mapping.
- Men and king movement in all relevant directions.
- Mandatory captures.
- Multi-jump continuation and branching.
- Promotion, including promotion ending a capture turn.
- Win by no pieces and by no legal moves.
- Threefold repetition and no-progress draw threshold/reset.
- Complete-turn undo/redo, including captures and promotion.
- AI legal move results, terminal positions, cancellation, and bounded search.
- Persistence round trips, malformed input, and schema version handling.
- Statistics being recorded exactly once.

Run the narrowest relevant test while iterating, then run the full test suite before finishing a step. Do not claim tests passed unless they were actually run.

## Build and dependency discipline

- Keep CMake configuration understandable.
- Document how wxWidgets and other dependencies are installed on macOS.
- Pin or constrain dependency versions reproducibly.
- Do not commit generated build output, local user settings, or temporary save files.
- Keep assets organized and load them through paths that work both in development and inside the `.app` bundle.

## Workflow and reporting

For each implementation step:

1. Summarize the intended change briefly.
2. Implement only that step unless a prerequisite fix is necessary.
3. Build and run relevant tests.
4. Inspect the diff for unrelated changes and unnecessary complexity.
5. Report files changed, tests run, results, and any remaining limitations.

Do not skip ahead in `PLAN.md` without an explicit request. If the plan needs revision, explain why and update the documentation consistently.
