#include "ui/game_text.h"

namespace checkers {

const char* sideName(Side side) noexcept {
    return side == Side::Red ? "Red" : "Black";
}

const char* difficultyName(Difficulty difficulty) noexcept {
    switch (difficulty) {
        case Difficulty::Easy:
            return "Easy";
        case Difficulty::Medium:
            return "Medium";
        case Difficulty::Hard:
            return "Hard";
    }
    return "";
}

int squareNumber(Square square) noexcept {
    if (!isPlayableSquare(square)) {
        return 0;
    }
    return square.row * (kBoardSize / 2) + square.col / 2 + 1;
}

std::string describeMove(const Move& move) {
    const char separator = move.isCapture() ? 'x' : '-';
    std::string text = std::to_string(squareNumber(move.from));
    for (const Square& landing : move.landings) {
        text += separator;
        text += std::to_string(squareNumber(landing));
    }
    return text;
}

std::string describeEndReason(const Game& game) {
    // Only meaningful for wins: the loser is the side the winner is not.
    const Side loser = game.status() == GameStatus::RedWins ? Side::Black : Side::Red;
    switch (game.endReason()) {
        case EndReason::None:
            return "";
        case EndReason::NoPieces:
            return std::string(sideName(loser)) + " has no pieces left";
        case EndReason::NoMoves:
            return std::string(sideName(loser)) + " has no legal moves";
        case EndReason::Repetition:
            return "The same position occurred three times";
        case EndReason::NoProgress:
            return "40 moves each without a capture or crowning";
    }
    return "";
}

int piecesCapturedBy(const Board& board, Side capturer) {
    const Side opponent = capturer == Side::Red ? Side::Black : Side::Red;
    return Board::startingPosition().countPieces(opponent) - board.countPieces(opponent);
}

}  // namespace checkers
