#pragma once

#include <atomic>
#include <optional>
#include <vector>

#include "game/board.h"
#include "game/game.h"
#include "game/rules.h"

namespace checkers {

inline constexpr int kManValue = 100;
inline constexpr int kKingValue = 150;
// A win scores kWinScore minus the plies needed to reach it, so faster wins score higher and
// slower losses score higher. No evaluation comes close to this.
inline constexpr int kWinScore = 100000;

enum class Evaluation {
    // Piece counts only: men and kings.
    Material,
    // Material plus piece advancement, men one step from crowning, center control, and mobility.
    Positional,
};

// Balance from `perspective`'s point of view: own minus the opponent's, higher is better.
int evaluateMaterial(const Board& board, Side perspective);
int evaluatePositional(const Board& board, Side perspective);
int evaluate(const Board& board, Side perspective, Evaluation evaluation);

struct SearchResult {
    // Empty when the side to move has no legal turn (the game is over).
    std::optional<Move> bestMove;
    // Score for the side to move at the root, higher is better.
    int score = 0;
    // Positions visited, including the root.
    long nodes = 0;
    // Depth of the last completed search; 0 if none completed (finished game).
    int depth = 0;
    // True if the search was stopped by its cancel flag; there is then no best move.
    bool cancelled = false;
};

// Positions the game has already been through (see Game::earlierPositions), oldest first and
// excluding the root. The searches use them to score a move that would repeat a position for
// the third time as a draw, exactly as the game itself would. Without them, only repetitions
// within the search itself are seen.
using EarlierPositions = std::vector<PositionKey>;

// Both searches work on copies of `root`, so no live game is touched, and look `depth` turns
// ahead over complete legal turns. Terminal positions score as wins, losses, or draws and
// everything else is scored by `evaluation` at the horizon. Requires depth >= 1.
//
// A position where the side to move must capture is not scored at the horizon: the search
// goes on, up to a few turns more, until the captures are played out. Otherwise a piece left
// hanging on the last turn would look safe. Draws by threefold repetition are found
// along the searched line, together with `earlier`.
//
// Plain minimax (written as negamax) visits every position. It is the reference the pruned
// search is checked against. Ties keep the first move generated.
SearchResult searchMinimax(const TurnState& root, int depth,
                           Evaluation evaluation = Evaluation::Material,
                           const EarlierPositions& earlier = {});

// Alpha-beta pruning with move ordering (captures and crowning first). It returns the same
// score as searchMinimax; among equally scored moves it keeps the first in its own order, so
// the best move can differ from minimax's but is never worse.
SearchResult searchAlphaBeta(const TurnState& root, int depth,
                             Evaluation evaluation = Evaluation::Material,
                             const EarlierPositions& earlier = {});

enum class Difficulty { Easy, Medium, Hard };

struct DifficultySettings {
    Evaluation evaluation;
    // Deepest iteration to search.
    int maxDepth;
    // Positions the search may visit before it stops. The first iteration (depth 1) is exempt.
    long nodeBudget;
};

// The side the computer plays and how hard it tries.
struct ComputerOpponent {
    Side side = Side::Red;
    Difficulty difficulty = Difficulty::Medium;
};

// Easy: depth 2, material only. Medium: material, up to depth 8, 20k positions. Hard: positional
// evaluation, up to depth 14, 200k positions. See DECISIONS.md for how these were chosen.
DifficultySettings settingsFor(Difficulty difficulty);

// Iterative deepening with alpha-beta: searches depth 1, 2, 3... until `maxDepth` or the node
// budget runs out, and returns the best move of the last iteration that finished (an iteration
// the budget interrupts is discarded). The budget counts positions, not time, so a given
// position and settings always give the same move. Returns no move if the game is over.
//
// `cancel`, if given, may be set from another thread; the search then stops within a few
// positions and returns no move with `cancelled` set. It is only read, never reset.
SearchResult searchBestMove(const TurnState& root, const DifficultySettings& settings,
                            const std::atomic<bool>* cancel = nullptr,
                            const EarlierPositions& earlier = {});
inline SearchResult searchBestMove(const TurnState& root, Difficulty difficulty,
                                   const EarlierPositions& earlier = {}) {
    return searchBestMove(root, settingsFor(difficulty), nullptr, earlier);
}

}  // namespace checkers
