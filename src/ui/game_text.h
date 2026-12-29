#pragma once

#include <string>

#include "ai/ai.h"
#include "game/board.h"
#include "game/game.h"
#include "game/rules.h"

namespace checkers {

// "Black" or "Red".
const char* sideName(Side side) noexcept;

// "Easy", "Medium" or "Hard".
const char* difficultyName(Difficulty difficulty) noexcept;

// Standard checkers square numbering, 1-32, counted from Black's side (row 0) left to right,
// top to bottom. Returns 0 for a square that is not playable.
int squareNumber(Square square) noexcept;

// Move notation: "11-15" for an ordinary move, "22x15" for a capture and "22x15x8" for a
// multi-jump, using the square numbers of the origin and each landing.
std::string describeMove(const Move& move);

// Why a finished game ended, such as "Red has no legal moves"; empty while it is ongoing.
std::string describeEndReason(const Game& game);

// Opponent pieces missing from the board compared with the standard starting position.
int piecesCapturedBy(const Board& board, Side capturer);

}  // namespace checkers
