#pragma once

#include <optional>
#include <string>
#include <vector>

#include "ai/ai.h"
#include "game/board.h"
#include "game/game.h"
#include "game/rules.h"
#include "ui/game_setup.h"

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

// One full move in the history: Black's turn and Red's reply (empty until played).
struct HistoryRow {
    std::string number;  // "1."
    std::string black;
    std::string red;
};

inline bool operator==(const HistoryRow& lhs, const HistoryRow& rhs) noexcept {
    return lhs.number == rhs.number && lhs.black == rhs.black && lhs.red == rhs.red;
}

// The applied turns as one row per full move, in notation. A game that starts with Red to move
// begins with a row whose Black cell is empty.
std::vector<HistoryRow> describeHistory(const Game& game);

// The side the status line is about: the one to move, or the winner; none for a draw.
std::optional<Side> statusSide(const Game& game);

struct StatusOptions {
    std::string blackName;
    std::string redName;
    // Adds the side's color after its name; the sidebar leaves it out because it shows the piece.
    bool withColour = true;
    // A multi-jump is under way.
    bool midJump = false;
    // The side to move has not picked a piece and must capture.
    bool mustCapture = false;
};

// The status line, such as "Player 1 (Black) to move: capture required" or, for a finished game,
// the result followed by a newline and the reason. A computer's name is not bracketed twice:
// "Computer (Medium) as Red".
std::string describeStatus(const Game& game, const GameSetup& setup, const StatusOptions& options);

// Opponent pieces missing from the board compared with the standard starting position.
int piecesCapturedBy(const Board& board, Side capturer);

}  // namespace checkers
