#include "game/rules.h"

#include <algorithm>
#include <cassert>

namespace checkers {

namespace {

constexpr int kFileDeltas[] = { -1, 1 };
constexpr int kRankDeltas[] = { -1, 1 };

struct Jump {
    Square to;
    Square capturedSquare;
    Piece capturedPiece;
};

int forwardDelta(Side side) noexcept {
    return side == Side::Black ? 1 : -1;
}

bool isPromotionRank(Side side, int row) noexcept {
    return side == Side::Black ? row == kBoardSize - 1 : row == 0;
}

bool isEmptyPlayableSquare(const Board& board, Square square) {
    return isPlayableSquare(square) && !board.pieceAt(square).has_value();
}

void addJumpIfValid(std::vector<Jump>& jumps, const Board& board, Side side, Square from,
                    Square to) {
    if (!isPlayableSquare(to) || board.pieceAt(to).has_value()) {
        return;
    }

    const Square capturedSquare{ (from.row + to.row) / 2, (from.col + to.col) / 2 };
    const auto capturedPiece = board.pieceAt(capturedSquare);
    if (!capturedPiece.has_value() || capturedPiece->side == side) {
        return;
    }
    jumps.push_back(Jump{ to, capturedSquare, *capturedPiece });
}

std::vector<Jump> singleJumps(const Board& board, Square from, Side side, PieceType type) {
    std::vector<Jump> jumps;

    if (type == PieceType::Man) {
        const int nextRow = from.row + 2 * forwardDelta(side);
        for (const int dCol : kFileDeltas) {
            addJumpIfValid(jumps, board, side, from, { nextRow, from.col + 2 * dCol });
        }
    } else {
        for (const int dRow : kRankDeltas) {
            for (const int dCol : kFileDeltas) {
                addJumpIfValid(jumps, board, side, from,
                               { from.row + 2 * dRow, from.col + 2 * dCol });
            }
        }
    }
    return jumps;
}

// Explores jumps by making each one on `board` and undoing it afterwards, so the board is
// unchanged when the call returns.
void collectCaptureSequences(Board& board, Side side, Square origin, Square current,
                             PieceType type, std::vector<Square>& landings,
                             std::vector<Piece>& captured, std::vector<Move>& out) {
    const std::vector<Jump> jumps = singleJumps(board, current, side, type);
    if (jumps.empty()) {
        if (!landings.empty()) {
            out.push_back(Move{ origin, landings, captured, false });
        }
        return;
    }

    for (const Jump& jump : jumps) {
        const Piece mover{ side, type };
        const bool promotes = type == PieceType::Man && isPromotionRank(side, jump.to.row);
        const PieceType nextType = promotes ? PieceType::King : type;

        board.clearSquare(current);
        board.clearSquare(jump.capturedSquare);
        board.setPiece(jump.to, Piece{ side, nextType });

        landings.push_back(jump.to);
        captured.push_back(jump.capturedPiece);
        if (promotes) {
            // A man crowned during a capture sequence ends the turn immediately.
            out.push_back(Move{ origin, landings, captured, true });
        } else {
            collectCaptureSequences(board, side, origin, jump.to, nextType, landings, captured,
                                    out);
        }
        captured.pop_back();
        landings.pop_back();

        board.clearSquare(jump.to);
        board.setPiece(jump.capturedSquare, jump.capturedPiece);
        board.setPiece(current, mover);
    }
}

void appendOrdinaryMoves(std::vector<Move>& moves, const Board& board, Side side, Square from,
                         const Piece& piece) {
    if (piece.type == PieceType::Man) {
        const int nextRow = from.row + forwardDelta(side);
        for (const int dCol : kFileDeltas) {
            const Square to{ nextRow, from.col + dCol };
            if (isEmptyPlayableSquare(board, to)) {
                moves.push_back(Move{ from, { to }, {}, isPromotionRank(side, to.row) });
            }
        }
    } else {
        for (const int dRow : kRankDeltas) {
            for (const int dCol : kFileDeltas) {
                const Square to{ from.row + dRow, from.col + dCol };
                if (isEmptyPlayableSquare(board, to)) {
                    moves.push_back(Move{ from, { to }, {}, false });
                }
            }
        }
    }
}

}  // namespace

std::vector<Move> generateOrdinaryMoves(const Board& board, Side side) {
    std::vector<Move> moves;

    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square from{ row, col };
            const auto piece = board.pieceAt(from);
            if (!piece.has_value() || piece->side != side) {
                continue;
            }
            appendOrdinaryMoves(moves, board, side, from, *piece);
        }
    }
    return moves;
}

std::vector<Move> generateCaptureSequences(const Board& board, Side side, Square from) {
    std::vector<Move> sequences;
    if (!isPlayableSquare(from)) {
        return sequences;
    }

    const auto piece = board.pieceAt(from);
    if (!piece.has_value() || piece->side != side) {
        return sequences;
    }

    Board scratch = board;
    std::vector<Square> landings;
    std::vector<Piece> captured;
    collectCaptureSequences(scratch, side, from, from, piece->type, landings, captured,
                            sequences);
    return sequences;
}

std::vector<Move> generateCaptures(const Board& board, Side side) {
    std::vector<Move> captures;

    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square from{ row, col };
            const auto piece = board.pieceAt(from);
            if (!piece.has_value() || piece->side != side) {
                continue;
            }

            const std::vector<Move> sequences = generateCaptureSequences(board, side, from);
            captures.insert(captures.end(), sequences.begin(), sequences.end());
        }
    }
    return captures;
}

std::vector<Move> generateLegalMoves(const Board& board, Side side) {
    std::vector<Move> moves = generateCaptures(board, side);
    if (moves.empty()) {
        moves = generateOrdinaryMoves(board, side);
    }
    return moves;
}

bool isLegalMove(const Board& board, Side side, const Move& move) {
    const std::vector<Move> legal = generateLegalMoves(board, side);
    return std::find(legal.begin(), legal.end(), move) != legal.end();
}

Board applyMove(const Board& board, const Move& move) {
    const bool isCapture = !move.captured.empty();
    if (move.landings.empty() || (isCapture && move.captured.size() != move.landings.size()) ||
        (!isCapture && move.landings.size() != 1)) {
        assert(false && "applyMove requires a complete move shape");
        return board;
    }

    Board result = board;
    const auto source = result.pieceAt(move.from);
    if (!source.has_value()) {
        assert(false && "applyMove requires a piece on the source square");
        return board;
    }

    Piece moved = *source;
    bool promoted = false;
    Square current = move.from;

    for (std::size_t i = 0; i < move.landings.size(); ++i) {
        const Square next = move.landings[i];
        if (!isPlayableSquare(next) || result.pieceAt(next).has_value()) {
            assert(false && "applyMove requires empty playable landing squares");
            return board;
        }

        if (isCapture) {
            const Square capturedSquare{ (current.row + next.row) / 2,
                                         (current.col + next.col) / 2 };
            const auto capturedPiece = result.pieceAt(capturedSquare);
            if (!capturedPiece.has_value() || *capturedPiece != move.captured[i]) {
                assert(false && "applyMove captured-piece mismatch");
                return board;
            }
            result.clearSquare(capturedSquare);
        }

        result.clearSquare(current);
        if (moved.type == PieceType::Man && isPromotionRank(moved.side, next.row)) {
            moved.type = PieceType::King;
            promoted = true;
        }
        result.setPiece(next, moved);
        current = next;
    }

    if (promoted != move.promoted) {
        assert(false && "applyMove promotion flag mismatch");
        return board;
    }
    return result;
}

}  // namespace checkers
