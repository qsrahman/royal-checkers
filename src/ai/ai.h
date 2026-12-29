#pragma once

#include <optional>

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
};

// Both searches work on copies of `root`, so no live game is touched, and look `depth` turns
// ahead over complete legal turns. Terminal positions score as wins, losses, or draws and
// everything else is scored by `evaluation` at the horizon. Requires depth >= 1.
//
// Plain minimax (written as negamax) visits every position. It is the reference the pruned
// search is checked against. Ties keep the first move generated.
SearchResult searchMinimax(const TurnState& root, int depth,
                           Evaluation evaluation = Evaluation::Material);

// Alpha-beta pruning with move ordering (captures and crowning first). It returns the same
// score as searchMinimax; among equally scored moves it keeps the first in its own order, so
// the best move can differ from minimax's but is never worse.
SearchResult searchAlphaBeta(const TurnState& root, int depth,
                             Evaluation evaluation = Evaluation::Material);

}  // namespace checkers
