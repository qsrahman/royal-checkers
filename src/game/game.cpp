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

Game::Game(Board board, Side sideToMove) {
    states_.push_back({ PositionKey{ std::move(board), sideToMove }, 0 });
}

const Board& Game::board() const noexcept {
    return currentState().position.board;
}

Side Game::sideToMove() const noexcept {
    return currentState().position.sideToMove;
}

GameStatus Game::status() const {
    const Board& currentBoard = board();
    const Side currentSide = sideToMove();
    const Side opponent = otherSide(currentSide);

    if (currentBoard.countPieces(currentSide) == 0) {
        return winStatus(opponent);
    }
    if (currentBoard.countPieces(opponent) == 0) {
        return winStatus(currentSide);
    }
    if (generateLegalMoves(currentBoard, currentSide).empty()) {
        return winStatus(opponent);
    }
    if (isThreefoldRepetition() || currentState().noProgressPlies >= kNoProgressDrawPlies) {
        return GameStatus::Draw;
    }
    return GameStatus::Ongoing;
}

std::vector<Move> Game::legalMoves() const {
    if (status() != GameStatus::Ongoing) {
        return {};
    }
    return generateLegalMoves(board(), sideToMove());
}

bool Game::isLegalMove(const Move& move) const {
    if (status() != GameStatus::Ongoing) {
        return false;
    }
    return checkers::isLegalMove(board(), sideToMove(), move);
}

bool Game::playMove(const Move& move) {
    if (status() != GameStatus::Ongoing) {
        return false;
    }
    if (!checkers::isLegalMove(board(), sideToMove(), move)) {
        return false;
    }

    if (currentIndex_ < moves_.size()) {
        moves_.resize(currentIndex_);
        states_.resize(currentIndex_ + 1);
    }

    const Snapshot& current = currentState();
    Snapshot next;
    next.position.board = applyMove(current.position.board, move);
    next.position.sideToMove = otherSide(current.position.sideToMove);
    // Draw rules only apply between complete turns, never mid-capture sequence.
    if (move.isCapture() || move.promoted) {
        next.noProgressPlies = 0;
    } else {
        next.noProgressPlies = current.noProgressPlies + 1;
    }

    states_.push_back(std::move(next));
    moves_.push_back(move);
    ++currentIndex_;
    return true;
}

bool Game::canUndo() const noexcept {
    return currentIndex_ > 0;
}

bool Game::canRedo() const noexcept {
    return currentIndex_ < moves_.size();
}

bool Game::undo() {
    if (!canUndo()) {
        return false;
    }
    --currentIndex_;
    return true;
}

bool Game::redo() {
    if (!canRedo()) {
        return false;
    }
    ++currentIndex_;
    return true;
}

std::vector<HistoryEntry> Game::moveHistory() const {
    std::vector<HistoryEntry> history;
    history.reserve(currentIndex_);
    for (std::size_t i = 0; i < currentIndex_; ++i) {
        history.push_back({ states_[i].position.sideToMove, moves_[i] });
    }
    return history;
}

const Game::Snapshot& Game::currentState() const noexcept {
    return states_[currentIndex_];
}

bool Game::isThreefoldRepetition() const {
    const PositionKey& current = currentState().position;
    int occurrences = 0;
    for (std::size_t i = 0; i <= currentIndex_; ++i) {
        if (states_[i].position == current) {
            if (++occurrences >= 3) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace checkers
