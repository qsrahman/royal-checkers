#include "game/game.h"

#include <algorithm>
#include <utility>

namespace checkers {

namespace {

Side otherSide(Side side) noexcept {
    return side == Side::Red ? Side::Black : Side::Red;
}

GameStatus winStatus(Side winner) noexcept {
    return winner == Side::Red ? GameStatus::RedWins : GameStatus::BlackWins;
}

}  // namespace

TurnState applyTurn(const TurnState& state, const Move& move) {
    TurnState next;
    next.board = applyMove(state.board, move);
    next.sideToMove = otherSide(state.sideToMove);
    // Draw rules only apply between complete turns, never mid-capture sequence.
    next.noProgressPlies = (move.isCapture() || move.promoted) ? 0 : state.noProgressPlies + 1;
    return next;
}

GameStatus statusOf(const TurnState& state, std::vector<Move>& legal) {
    legal.clear();
    const Side current = state.sideToMove;
    const Side opponent = otherSide(current);

    if (state.board.countPieces(current) == 0) {
        return winStatus(opponent);
    }
    if (state.board.countPieces(opponent) == 0) {
        return winStatus(current);
    }

    std::vector<Move> moves = generateLegalMoves(state.board, current);
    if (moves.empty()) {
        return winStatus(opponent);
    }
    if (state.noProgressPlies >= kNoProgressDrawPlies) {
        return GameStatus::Draw;
    }
    legal = std::move(moves);
    return GameStatus::Ongoing;
}

Game::Game() : Game(Board::startingPosition(), Side::Black) {}

Game::Game(Board board, Side sideToMove, int noProgressPlies) {
    states_.push_back(makeSnapshot(TurnState{ std::move(board), sideToMove, noProgressPlies }));
}

const Board& Game::board() const noexcept {
    return currentState().state.board;
}

Side Game::sideToMove() const noexcept {
    return currentState().state.sideToMove;
}

PositionKey Game::position() const noexcept {
    return PositionKey{ board(), sideToMove() };
}

const TurnState& Game::turnState() const noexcept {
    return currentState().state;
}

const TurnState& Game::initialState() const noexcept {
    return states_.front().state;
}

const std::vector<Move>& Game::recordedMoves() const noexcept {
    return moves_;
}

std::size_t Game::appliedCount() const noexcept {
    return currentIndex_;
}

std::vector<PositionKey> Game::earlierPositions() const {
    const std::size_t count =
        std::min(currentIndex_, static_cast<std::size_t>(currentState().state.noProgressPlies));
    std::vector<PositionKey> positions;
    positions.reserve(count);
    for (std::size_t i = currentIndex_ - count; i < currentIndex_; ++i) {
        positions.push_back({ states_[i].state.board, states_[i].state.sideToMove });
    }
    return positions;
}

GameStatus Game::status() const noexcept {
    return currentState().status;
}

EndReason Game::endReason() const noexcept {
    const Snapshot& current = currentState();
    switch (current.status) {
        case GameStatus::Ongoing:
            return EndReason::None;
        case GameStatus::Draw:
            return current.state.noProgressPlies >= kNoProgressDrawPlies ? EndReason::NoProgress
                                                                         : EndReason::Repetition;
        case GameStatus::RedWins:
        case GameStatus::BlackWins:
            break;
    }
    const Board& board = current.state.board;
    return board.countPieces(Side::Red) == 0 || board.countPieces(Side::Black) == 0
               ? EndReason::NoPieces
               : EndReason::NoMoves;
}

const std::vector<Move>& Game::legalMoves() const noexcept {
    return currentState().legal;
}

bool Game::isLegalMove(const Move& move) const {
    const std::vector<Move>& legal = legalMoves();
    return std::find(legal.begin(), legal.end(), move) != legal.end();
}

bool Game::captureRequired() const noexcept {
    const std::vector<Move>& legal = legalMoves();
    return !legal.empty() && legal.front().isCapture();
}

bool Game::playMove(const Move& move) {
    if (!isLegalMove(move)) {
        return false;
    }

    if (currentIndex_ < moves_.size()) {
        moves_.resize(currentIndex_);
        states_.resize(currentIndex_ + 1);
    }

    states_.push_back(makeSnapshot(applyTurn(currentState().state, move)));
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
        history.push_back({ states_[i].state.sideToMove, moves_[i] });
    }
    return history;
}

const Move* Game::lastMove() const noexcept {
    return currentIndex_ > 0 ? &moves_[currentIndex_ - 1] : nullptr;
}

const Game::Snapshot& Game::currentState() const noexcept {
    return states_[currentIndex_];
}

Game::Snapshot Game::makeSnapshot(TurnState state) const {
    Snapshot snapshot;
    snapshot.status = statusOf(state, snapshot.legal);

    // Wins take precedence over draws, so repetition only matters for an ongoing game.
    if (snapshot.status == GameStatus::Ongoing) {
        // Counts the new state itself plus earlier occurrences in the applied history.
        int occurrences = 1;
        for (const Snapshot& earlier : states_) {
            if (earlier.state.sideToMove == state.sideToMove &&
                earlier.state.board == state.board) {
                ++occurrences;
            }
        }
        if (occurrences >= 3) {
            snapshot.status = GameStatus::Draw;
            snapshot.legal.clear();
        }
    }
    snapshot.state = std::move(state);
    return snapshot;
}

}  // namespace checkers
