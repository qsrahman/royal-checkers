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

std::vector<HistoryRow> describeHistory(const Game& game) {
    std::vector<HistoryRow> rows;
    for (const HistoryEntry& entry : game.moveHistory()) {
        if (entry.side == Side::Black || rows.empty() || !rows.back().red.empty()) {
            rows.push_back({ std::to_string(rows.size() + 1) + ".", "", "" });
        }
        (entry.side == Side::Black ? rows.back().black : rows.back().red) =
            describeMove(entry.move);
    }
    return rows;
}

std::optional<Side> statusSide(const Game& game) {
    switch (game.status()) {
        case GameStatus::Ongoing:
            return game.sideToMove();
        case GameStatus::BlackWins:
            return Side::Black;
        case GameStatus::RedWins:
            return Side::Red;
        case GameStatus::Draw:
            break;
    }
    return std::nullopt;
}

std::string describeStatus(const Game& game, const GameSetup& setup, const StatusOptions& options) {
    const auto label = [&](Side side) {
        const std::string& name = side == Side::Black ? options.blackName : options.redName;
        if (!options.withColour) {
            return name;
        }
        return setup.isComputer(side) ? name + " as " + sideName(side)
                                      : name + " (" + sideName(side) + ")";
    };

    const std::string reason = describeEndReason(game);
    switch (game.status()) {
        case GameStatus::RedWins:
            return label(Side::Red) + " wins\n" + reason;
        case GameStatus::BlackWins:
            return label(Side::Black) + " wins\n" + reason;
        case GameStatus::Draw:
            return "Draw\n" + reason;
        case GameStatus::Ongoing:
            break;
    }

    const Side side = game.sideToMove();
    std::string text = label(side);
    if (setup.isComputer(side)) {
        return text + " is thinking\xE2\x80\xA6";
    }
    text += " to move";
    if (options.midJump) {
        text += ": continue the jump";
    } else if (options.mustCapture) {
        text += ": capture required";
    }
    return text;
}

int piecesCapturedBy(const Board& board, Side capturer) {
    const Side opponent = opponentOf(capturer);
    return Board::startingPosition().countPieces(opponent) - board.countPieces(opponent);
}

}  // namespace checkers
