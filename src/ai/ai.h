#pragma once

#include <optional>

#include "game/board.h"
#include "game/game.h"
#include "game/rules.h"

namespace checkers {

inline constexpr int kManValue = 100;
inline constexpr int kKingValue = 150;
// A win scores kWinScore minus the plies needed to reach it, so faster wins score higher and
// slower losses score higher. Material never comes close to this.
inline constexpr int kWinScore = 100000;

// Material balance from `perspective`'s point of view: own pieces minus the opponent's, with
// kings worth more than men.
int evaluateMaterial(const Board& board, Side perspective);

struct SearchResult {
    // Empty when the side to move has no legal turn (the game is over).
    std::optional<Move> bestMove;
    // Score for the side to move at the root, higher is better.
    int score = 0;
    // Positions visited, including the root.
    long nodes = 0;
};

// Plain minimax (written as negamax) over complete legal turns, `depth` turns deep. The
// search works on copies of `root`, so no live game is touched. Terminal positions score as
// wins, losses, or draws; everything else is scored by material at the horizon. Ties keep
// the first move generated, so results are deterministic. Requires depth >= 1.
SearchResult searchMinimax(const TurnState& root, int depth);

}  // namespace checkers
