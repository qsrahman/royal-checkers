#include "game/game.h"

#include <utility>

namespace checkers {

namespace {

constexpr int kNoProgressDrawPlies = 80;

Side otherSide(Side side) noexcept {
    return side == Side::Red ? Side::Black : Side::Red;
}

GameStatus winStatus(Side winner) noexcept {
    return winner == Side::Red ? GameStatus::RedWins : GameStatus::BlackWins;
}

}  // namespace

Game::Game() : Game(Board::startingPosition(), Side::Black) {}

Game::Game(Board board, Side sideToMove) : board_(std::move(board)), sideToMove_(sideToMove) {
    positions_.push_back({ board_, sideToMove_ });
}

const Board& Game::board() const noexcept {
    return board_;
}

Side Game::sideToMove() const noexcept {
    return sideToMove_;
}

GameStatus Game::status() const {
    const Side opponent = otherSide(sideToMove_);

    if (board_.countPieces(sideToMove_) == 0) {
        return winStatus(opponent);
    }
    if (board_.countPieces(opponent) == 0) {
        return winStatus(sideToMove_);
    }
    if (generateLegalMoves(board_, sideToMove_).empty()) {
        return winStatus(opponent);
    }
    if (isThreefoldRepetition() || noProgressPlies_ >= kNoProgressDrawPlies) {
        return GameStatus::Draw;
    }
    return GameStatus::Ongoing;
}

std::vector<Move> Game::legalMoves() const {
    if (status() != GameStatus::Ongoing) {
        return {};
    }
    return generateLegalMoves(board_, sideToMove_);
}

bool Game::isLegalMove(const Move& move) const {
    if (status() != GameStatus::Ongoing) {
        return false;
    }
    return checkers::isLegalMove(board_, sideToMove_, move);
}

bool Game::playMove(const Move& move) {
    if (status() != GameStatus::Ongoing) {
        return false;
    }
    if (!checkers::isLegalMove(board_, sideToMove_, move)) {
        return false;
    }

    // Draw rules only apply between complete turns, never mid-capture sequence.
    board_ = applyMove(board_, move);
    if (move.isCapture() || move.promoted) {
        noProgressPlies_ = 0;
    } else {
        ++noProgressPlies_;
    }
    sideToMove_ = otherSide(sideToMove_);
    positions_.push_back({ board_, sideToMove_ });
    return true;
}

bool Game::isThreefoldRepetition() const {
    int occurrences = 0;
    const PositionKey current{ board_, sideToMove_ };
    for (const PositionKey& position : positions_) {
        if (position == current) {
            if (++occurrences >= 3) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace checkers
