#include "ui/game_text.h"

namespace checkers {

const char* sideName(Side side) noexcept {
    return side == Side::Red ? "Red" : "Black";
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

int piecesCapturedBy(const Board& board, Side capturer) {
    const Side opponent = capturer == Side::Red ? Side::Black : Side::Red;
    return Board::startingPosition().countPieces(opponent) - board.countPieces(opponent);
}

}  // namespace checkers
