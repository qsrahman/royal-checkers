#include <gtest/gtest.h>

#include <algorithm>
#include <ostream>
#include <tuple>
#include <utility>
#include <vector>

#include "game/board.h"
#include "game/rules.h"

namespace checkers {

std::ostream& operator<<(std::ostream& os, const Move& move) {
    os << "(" << move.from.row << "," << move.from.col << ")";
    for (const Square& landing : move.landings) {
        os << " -> (" << landing.row << "," << landing.col << ")";
    }
    if (!move.captured.empty()) {
        os << " x" << move.captured.size();
    }
    if (move.promoted) {
        os << " king";
    }
    return os;
}

namespace {

// Legality is whatever the engine generates for the side.
bool isLegalMove(const Board& board, Side side, const Move& move) {
    const std::vector<Move> legal = generateLegalMoves(board, side);
    return std::find(legal.begin(), legal.end(), move) != legal.end();
}

Square at(int row, int col) {
    return Square{ row, col };
}

Piece man(Side side) {
    return Piece{ side, PieceType::Man };
}

Piece king(Side side) {
    return Piece{ side, PieceType::King };
}

Move makeMove(std::vector<Square> path, std::vector<Piece> captured = {}, bool promoted = false) {
    Move move;
    move.from = path.front();
    move.landings.assign(path.begin() + 1, path.end());
    move.captured = std::move(captured);
    move.promoted = promoted;
    return move;
}

Move ordinary(int fromRow, int fromCol, int toRow, int toCol, bool promoted = false) {
    return makeMove({ at(fromRow, fromCol), at(toRow, toCol) }, {}, promoted);
}

// Membership checks over the generators, which are the engine's only move sources.
bool isOrdinaryMoveValid(const Board& board, Side side, const Move& move) {
    const std::vector<Move> moves = generateOrdinaryMoves(board, side);
    return std::find(moves.begin(), moves.end(), move) != moves.end();
}

bool isCaptureMoveValid(const Board& board, Side side, const Move& move) {
    const std::vector<Move> moves = generateCaptures(board, side);
    return move.isCapture() && std::find(moves.begin(), moves.end(), move) != moves.end();
}

bool squareLess(const Square& lhs, const Square& rhs) {
    return std::tie(lhs.row, lhs.col) < std::tie(rhs.row, rhs.col);
}

bool pieceLess(const Piece& lhs, const Piece& rhs) {
    return std::tie(lhs.side, lhs.type) < std::tie(rhs.side, rhs.type);
}

bool squareVectorLess(const std::vector<Square>& lhs, const std::vector<Square>& rhs) {
    return std::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), squareLess);
}

bool pieceVectorLess(const std::vector<Piece>& lhs, const std::vector<Piece>& rhs) {
    return std::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), pieceLess);
}

bool moveLess(const Move& lhs, const Move& rhs) {
    if (lhs.from != rhs.from) {
        return squareLess(lhs.from, rhs.from);
    }
    if (lhs.landings != rhs.landings) {
        return squareVectorLess(lhs.landings, rhs.landings);
    }
    if (lhs.captured != rhs.captured) {
        return pieceVectorLess(lhs.captured, rhs.captured);
    }
    return lhs.promoted < rhs.promoted;
}

void expectMoves(std::vector<Move> actual, std::vector<Move> expected) {
    std::sort(actual.begin(), actual.end(), moveLess);
    std::sort(expected.begin(), expected.end(), moveLess);
    EXPECT_EQ(actual, expected);
}

TEST(OrdinaryMovesTest, BlackManMovesDiagonallyForward) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));

    expectMoves(generateOrdinaryMoves(board, Side::Black),
                { ordinary(3, 2, 4, 1), ordinary(3, 2, 4, 3) });
}

TEST(OrdinaryMovesTest, RedManMovesDiagonallyForward) {
    Board board;
    board.setPiece({ 4, 5 }, man(Side::Red));

    expectMoves(generateOrdinaryMoves(board, Side::Red),
                { ordinary(4, 5, 3, 4), ordinary(4, 5, 3, 6) });
}

TEST(OrdinaryMovesTest, KingMovesInAllFourDiagonalDirections) {
    for (const Side side : { Side::Red, Side::Black }) {
        Board board;
        board.setPiece({ 3, 2 }, king(side));

        expectMoves(generateOrdinaryMoves(board, side),
                    { ordinary(3, 2, 2, 1), ordinary(3, 2, 2, 3), ordinary(3, 2, 4, 1),
                      ordinary(3, 2, 4, 3) });
    }
}

TEST(OrdinaryMovesTest, MovesAtBoardEdgesStayOnBoard) {
    {
        Board board;
        board.setPiece({ 3, 0 }, man(Side::Black));
        expectMoves(generateOrdinaryMoves(board, Side::Black), { ordinary(3, 0, 4, 1) });
    }
    {
        Board board;
        board.setPiece({ 4, 7 }, man(Side::Red));
        expectMoves(generateOrdinaryMoves(board, Side::Red), { ordinary(4, 7, 3, 6) });
    }
    {
        Board board;
        board.setPiece({ 0, 1 }, king(Side::Black));
        expectMoves(generateOrdinaryMoves(board, Side::Black),
                    { ordinary(0, 1, 1, 0), ordinary(0, 1, 1, 2) });
    }
    {
        Board board;
        board.setPiece({ 7, 6 }, king(Side::Red));
        expectMoves(generateOrdinaryMoves(board, Side::Red),
                    { ordinary(7, 6, 6, 5), ordinary(7, 6, 6, 7) });
    }
}

TEST(OrdinaryMovesTest, OnlyRequestedSideGeneratesMoves) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 5 }, man(Side::Red));

    expectMoves(generateOrdinaryMoves(board, Side::Black),
                { ordinary(3, 2, 4, 1), ordinary(3, 2, 4, 3) });
    expectMoves(generateOrdinaryMoves(board, Side::Red),
                { ordinary(4, 5, 3, 4), ordinary(4, 5, 3, 6) });
}

TEST(OrdinaryMovesTest, OpponentPiecesBlockDestinations) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 4, 1 }, man(Side::Red));
    board.setPiece({ 2, 3 }, man(Side::Red));

    expectMoves(generateOrdinaryMoves(board, Side::Black),
                { ordinary(3, 2, 2, 1), ordinary(3, 2, 4, 3) });
}

TEST(OrdinaryMovesTest, OwnPiecesBlockDestinations) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 4, 1 }, man(Side::Black));

    expectMoves(generateOrdinaryMoves(board, Side::Black),
                { ordinary(3, 2, 2, 1), ordinary(3, 2, 2, 3), ordinary(3, 2, 4, 3),
                  ordinary(4, 1, 5, 0), ordinary(4, 1, 5, 2) });
}

TEST(OrdinaryMovesTest, ManReachingBackRankGeneratesPromotingMove) {
    {
        Board board;
        board.setPiece({ 6, 1 }, man(Side::Black));
        expectMoves(generateOrdinaryMoves(board, Side::Black),
                    { ordinary(6, 1, 7, 0, true), ordinary(6, 1, 7, 2, true) });
    }
    {
        Board board;
        board.setPiece({ 1, 2 }, man(Side::Red));
        expectMoves(generateOrdinaryMoves(board, Side::Red),
                    { ordinary(1, 2, 0, 1, true), ordinary(1, 2, 0, 3, true) });
    }
}

TEST(OrdinaryMovesTest, StandardStartingPositionHasSevenMovesPerSide) {
    const Board board = Board::startingPosition();

    const std::vector<Move> blackMoves = generateOrdinaryMoves(board, Side::Black);
    const std::vector<Move> redMoves = generateOrdinaryMoves(board, Side::Red);

    expectMoves(blackMoves, { ordinary(2, 1, 3, 0), ordinary(2, 1, 3, 2), ordinary(2, 3, 3, 2),
                              ordinary(2, 3, 3, 4), ordinary(2, 5, 3, 4), ordinary(2, 5, 3, 6),
                              ordinary(2, 7, 3, 6) });
    expectMoves(redMoves, { ordinary(5, 0, 4, 1), ordinary(5, 2, 4, 1), ordinary(5, 2, 4, 3),
                            ordinary(5, 4, 4, 3), ordinary(5, 4, 4, 5), ordinary(5, 6, 4, 5),
                            ordinary(5, 6, 4, 7) });

    for (const Move& move : blackMoves) {
        EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Black, move)) << move;
    }
    for (const Move& move : redMoves) {
        EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Red, move)) << move;
    }
}

TEST(OrdinaryMoveValidationTest, AcceptsValidManAndKingMoves) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 5 }, king(Side::Red));

    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 4, 1)));
    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 4, 3)));
    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Red, ordinary(4, 5, 3, 4)));
    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Red, ordinary(4, 5, 5, 4)));
}

TEST(OrdinaryMoveValidationTest, RejectsNonDiagonalAndMultiSquareMoves) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 3, 4)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 5, 2)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 5, 0)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 3, 2)));
}

TEST(OrdinaryMoveValidationTest, RejectsBackwardMovesForMen) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 5 }, man(Side::Red));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 2, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 2, 3)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, ordinary(4, 5, 5, 4)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, ordinary(4, 5, 5, 6)));
}

TEST(OrdinaryMoveValidationTest, RejectsWrongSideOrEmptySource) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, ordinary(3, 2, 4, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(1, 0, 2, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, ordinary(1, 0, 2, 1)));
}

TEST(OrdinaryMoveValidationTest, RejectsOccupiedDestinations) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 1 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 4, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 4, 3)));
}

TEST(OrdinaryMoveValidationTest, RejectsOffBoardSquares) {
    Board board;
    board.setPiece({ 3, 0 }, man(Side::Black));
    board.setPiece({ 0, 1 }, man(Side::Black));
    board.setPiece({ 7, 0 }, man(Side::Red));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 0, 4, -1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(0, 1, -1, 0)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(-1, 1, 0, 0)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, ordinary(7, 0, 8, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(8, 1, 7, 0)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, ordinary(7, 0, 6, 8)));
}

TEST(OrdinaryMoveValidationTest, RejectsWrongMoveShapeOrPromotionFlag) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 6, 1 }, man(Side::Black));
    board.setPiece({ 6, 3 }, king(Side::Black));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black,
                                     makeMove({ at(3, 2), at(4, 1) }, { man(Side::Red) })));
    EXPECT_FALSE(
        isOrdinaryMoveValid(board, Side::Black, makeMove({ at(3, 2), at(4, 1), at(5, 0) })));

    Move malformed;
    malformed.from = at(3, 2);
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, malformed));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(3, 2, 4, 1, true)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(6, 1, 7, 0, false)));
    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Black, ordinary(6, 1, 7, 0, true)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, ordinary(6, 3, 7, 2, true)));
    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Black, ordinary(6, 3, 7, 2, false)));
}

TEST(MoveApplyTest, MovesPieceAndLeavesOriginalBoardUnchanged) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 0, 1 }, man(Side::Red));
    const Board before = board;

    const Board after = applyMove(board, ordinary(3, 2, 4, 1));

    EXPECT_FALSE(after.pieceAt({ 3, 2 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 4, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 4, 1 }), man(Side::Black));
    ASSERT_TRUE(after.pieceAt({ 0, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 0, 1 }), man(Side::Red));
    EXPECT_EQ(after.countPieces(Side::Black), 1);
    EXPECT_EQ(board, before);
}

TEST(MoveApplyTest, BlackManIsCrownedOnRedBackRank) {
    Board board;
    board.setPiece({ 6, 1 }, man(Side::Black));

    for (const Square destination : { at(7, 0), at(7, 2) }) {
        const Move move = ordinary(6, 1, destination.row, destination.col, true);
        ASSERT_TRUE(isOrdinaryMoveValid(board, Side::Black, move)) << move;
        const Board after = applyMove(board, move);
        EXPECT_FALSE(after.pieceAt({ 6, 1 }).has_value());
        ASSERT_TRUE(after.pieceAt(destination).has_value());
        EXPECT_EQ(*after.pieceAt(destination), king(Side::Black));
        EXPECT_EQ(after.countPieces(Side::Black), 1);
    }
}

TEST(MoveApplyTest, RedManIsCrownedOnBlackBackRank) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Red));

    for (const Square destination : { at(0, 1), at(0, 3) }) {
        const Move move = ordinary(1, 2, destination.row, destination.col, true);
        ASSERT_TRUE(isOrdinaryMoveValid(board, Side::Red, move)) << move;
        const Board after = applyMove(board, move);
        EXPECT_FALSE(after.pieceAt({ 1, 2 }).has_value());
        ASSERT_TRUE(after.pieceAt(destination).has_value());
        EXPECT_EQ(*after.pieceAt(destination), king(Side::Red));
        EXPECT_EQ(after.countPieces(Side::Red), 1);
    }
}

TEST(MoveApplyTest, ManNotReachingBackRankStaysMan) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));

    const Board after = applyMove(board, ordinary(3, 2, 4, 1));

    ASSERT_TRUE(after.pieceAt({ 4, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 4, 1 }), man(Side::Black));
}

TEST(MoveApplyTest, KingRemainsKingOnBackRank) {
    Board board;
    board.setPiece({ 6, 1 }, king(Side::Black));

    const Board after = applyMove(board, ordinary(6, 1, 7, 2));

    ASSERT_TRUE(after.pieceAt({ 7, 2 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 7, 2 }), king(Side::Black));
}

TEST(MoveApplyTest, SingleCaptureRemovesJumpedPieceAndLeavesOriginalBoardUnchanged) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 0, 1 }, man(Side::Red));
    const Board before = board;
    const Move move = makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) });

    const Board after = applyMove(board, move);

    EXPECT_FALSE(after.pieceAt({ 3, 2 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 4, 3 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 5, 4 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 5, 4 }), man(Side::Black));
    ASSERT_TRUE(after.pieceAt({ 0, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 0, 1 }), man(Side::Red));
    EXPECT_EQ(after.countPieces(Side::Black), 1);
    EXPECT_EQ(after.countPieces(Side::Red), 1);
    EXPECT_EQ(board, before);
}

TEST(MoveApplyTest, KingCaptureRemovesJumpedPiece) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 2, 3 }, man(Side::Red));

    const Board after = applyMove(board, makeMove({ at(3, 2), at(1, 4) }, { man(Side::Red) }));

    EXPECT_FALSE(after.pieceAt({ 3, 2 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 2, 3 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 1, 4 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 1, 4 }), king(Side::Black));
    EXPECT_EQ(after.countPieces(Side::Red), 0);
}

TEST(MoveApplyTest, BlackManIsCrownedAfterCapturingOnRedBackRank) {
    Board board;
    board.setPiece({ 5, 2 }, man(Side::Black));
    board.setPiece({ 6, 3 }, man(Side::Red));
    const Move move = makeMove({ at(5, 2), at(7, 4) }, { man(Side::Red) }, true);
    ASSERT_TRUE(isCaptureMoveValid(board, Side::Black, move)) << move;

    const Board after = applyMove(board, move);

    EXPECT_FALSE(after.pieceAt({ 5, 2 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 6, 3 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 7, 4 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 7, 4 }), king(Side::Black));
    EXPECT_EQ(after.countPieces(Side::Red), 0);
}

TEST(MoveApplyTest, RedManIsCrownedAfterCapturingOnBlackBackRank) {
    Board board;
    board.setPiece({ 2, 3 }, man(Side::Red));
    board.setPiece({ 1, 2 }, man(Side::Black));
    const Move move = makeMove({ at(2, 3), at(0, 1) }, { man(Side::Black) }, true);
    ASSERT_TRUE(isCaptureMoveValid(board, Side::Red, move)) << move;

    const Board after = applyMove(board, move);

    EXPECT_FALSE(after.pieceAt({ 2, 3 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 1, 2 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 0, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 0, 1 }), king(Side::Red));
    EXPECT_EQ(after.countPieces(Side::Black), 0);
}

TEST(CaptureGenerationTest, BlackManCapturesDiagonallyForwardInBothDirections) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 1 }, man(Side::Red));
    board.setPiece({ 4, 3 }, man(Side::Red));

    expectMoves(generateCaptures(board, Side::Black),
                { makeMove({ at(3, 2), at(5, 0) }, { man(Side::Red) }),
                  makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) }) });
}

TEST(CaptureGenerationTest, RedManCapturesDiagonallyForwardInBothDirections) {
    Board board;
    board.setPiece({ 4, 5 }, man(Side::Red));
    board.setPiece({ 3, 4 }, man(Side::Black));
    board.setPiece({ 3, 6 }, man(Side::Black));

    expectMoves(generateCaptures(board, Side::Red),
                { makeMove({ at(4, 5), at(2, 3) }, { man(Side::Black) }),
                  makeMove({ at(4, 5), at(2, 7) }, { man(Side::Black) }) });
}

TEST(CaptureGenerationTest, MenCannotCaptureBackward) {
    Board blackBoard;
    blackBoard.setPiece({ 3, 2 }, man(Side::Black));
    blackBoard.setPiece({ 2, 1 }, man(Side::Red));
    blackBoard.setPiece({ 2, 3 }, man(Side::Red));
    EXPECT_TRUE(generateCaptures(blackBoard, Side::Black).empty());

    Board redBoard;
    redBoard.setPiece({ 4, 5 }, man(Side::Red));
    redBoard.setPiece({ 5, 4 }, man(Side::Black));
    redBoard.setPiece({ 5, 6 }, man(Side::Black));
    EXPECT_TRUE(generateCaptures(redBoard, Side::Red).empty());
}

TEST(CaptureGenerationTest, KingsCaptureInAllFourDiagonalDirections) {
    for (const Side side : { Side::Red, Side::Black }) {
        const Side opponent = side == Side::Red ? Side::Black : Side::Red;
        Board board;
        board.setPiece({ 3, 2 }, king(side));
        board.setPiece({ 2, 1 }, man(opponent));
        board.setPiece({ 2, 3 }, man(opponent));
        board.setPiece({ 4, 1 }, man(opponent));
        board.setPiece({ 4, 3 }, man(opponent));

        expectMoves(generateCaptures(board, side),
                    { makeMove({ at(3, 2), at(1, 0) }, { man(opponent) }),
                      makeMove({ at(3, 2), at(1, 4) }, { man(opponent) }),
                      makeMove({ at(3, 2), at(5, 0) }, { man(opponent) }),
                      makeMove({ at(3, 2), at(5, 4) }, { man(opponent) }) });
    }
}

TEST(CaptureGenerationTest, OwnPiecesCannotBeJumped) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Black));

    EXPECT_TRUE(generateCaptures(board, Side::Black).empty());
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Black,
                                    makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) })));
}

TEST(CaptureGenerationTest, LandingSquareMustBeEmptyAndOnBoard) {
    {
        Board board;
        board.setPiece({ 3, 2 }, man(Side::Black));
        board.setPiece({ 4, 3 }, man(Side::Red));
        board.setPiece({ 5, 4 }, man(Side::Black));
        EXPECT_TRUE(generateCaptures(board, Side::Black).empty());
    }
    {
        Board board;
        board.setPiece({ 3, 2 }, man(Side::Black));
        board.setPiece({ 4, 3 }, man(Side::Red));
        board.setPiece({ 5, 4 }, man(Side::Red));
        EXPECT_TRUE(generateCaptures(board, Side::Black).empty());
    }
    {
        Board board;
        board.setPiece({ 6, 5 }, man(Side::Black));
        board.setPiece({ 7, 6 }, king(Side::Red));
        EXPECT_TRUE(generateCaptures(board, Side::Black).empty());
    }
    {
        Board board;
        board.setPiece({ 5, 6 }, man(Side::Black));
        board.setPiece({ 6, 7 }, king(Side::Red));
        EXPECT_TRUE(generateCaptures(board, Side::Black).empty());
    }
}

TEST(CaptureGenerationTest, KingsAndMenCanBeJumped) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 3 }, king(Side::Red));

    expectMoves(generateCaptures(board, Side::Black),
                { makeMove({ at(3, 2), at(5, 4) }, { king(Side::Red) }) });
}

TEST(CaptureGenerationTest, BothSidesGenerateTheirOwnCaptures) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));

    expectMoves(generateCaptures(board, Side::Black),
                { makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) }) });
    expectMoves(generateCaptures(board, Side::Red),
                { makeMove({ at(4, 3), at(2, 1) }, { man(Side::Black) }) });
}

TEST(CaptureGenerationTest, CapturedPieceIsNotAvailableForAnotherJump) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));

    expectMoves(generateCaptures(board, Side::Black),
                { makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) }) });
}

TEST(CaptureValidationTest, DistinguishesLegalAndIllegalJumps) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));
    const Move valid = makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) });

    EXPECT_TRUE(isCaptureMoveValid(board, Side::Black, valid));
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Red, valid));
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Black, ordinary(3, 2, 4, 3)));
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Black,
                                    makeMove({ at(3, 2), at(5, 2) }, { man(Side::Red) })));
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Black,
                                    makeMove({ at(3, 2), at(6, 5) }, { man(Side::Red) })));
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Black,
                                    makeMove({ at(3, 2), at(2, 3) }, { man(Side::Red) })));
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Black,
                                    makeMove({ at(3, 2), at(5, 4) }, { king(Side::Red) })));
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Black,
                                    makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) }, true)));

    Board emptyAdjacent;
    emptyAdjacent.setPiece({ 3, 2 }, man(Side::Black));
    EXPECT_FALSE(isCaptureMoveValid(emptyAdjacent, Side::Black, valid));
}

TEST(MandatoryCaptureTest, CaptureExcludesAllOrdinaryMoves) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 3, 6 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));
    const Move capture = makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) });

    EXPECT_FALSE(generateOrdinaryMoves(board, Side::Black).empty());
    expectMoves(generateCaptures(board, Side::Black), { capture });
    expectMoves(generateLegalMoves(board, Side::Black), { capture });

    EXPECT_TRUE(isLegalMove(board, Side::Black, capture));
    EXPECT_FALSE(isLegalMove(board, Side::Black, ordinary(3, 6, 4, 5)));
    EXPECT_FALSE(isLegalMove(board, Side::Black, ordinary(3, 2, 4, 1)));
    EXPECT_FALSE(
        isLegalMove(board, Side::Black, makeMove({ at(3, 2), at(5, 0) }, { man(Side::Red) })));
}

TEST(MandatoryCaptureTest, OrdinaryMovesAreLegalWhenNoCaptureExists) {
    Board board;
    board.setPiece({ 3, 6 }, man(Side::Black));

    EXPECT_TRUE(generateCaptures(board, Side::Black).empty());
    expectMoves(generateLegalMoves(board, Side::Black),
                { ordinary(3, 6, 4, 5), ordinary(3, 6, 4, 7) });
    EXPECT_TRUE(isLegalMove(board, Side::Black, ordinary(3, 6, 4, 5)));
    EXPECT_TRUE(isLegalMove(board, Side::Black, ordinary(3, 6, 4, 7)));
    EXPECT_FALSE(isLegalMove(board, Side::Black, ordinary(3, 6, 5, 4)));
}

TEST(MandatoryCaptureTest, StandardStartingPositionUsesOrdinaryMovesForBothSides) {
    const Board board = Board::startingPosition();

    EXPECT_TRUE(generateCaptures(board, Side::Black).empty());
    EXPECT_TRUE(generateCaptures(board, Side::Red).empty());
    EXPECT_EQ(generateLegalMoves(board, Side::Black), generateOrdinaryMoves(board, Side::Black));
    EXPECT_EQ(generateLegalMoves(board, Side::Red), generateOrdinaryMoves(board, Side::Red));
}

TEST(MandatoryCaptureTest, AllAvailableCapturesAreLegal) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 2, 3 }, man(Side::Red));

    const Move single = makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) });
    const Move multi =
        makeMove({ at(1, 2), at(3, 4), at(5, 2) }, { man(Side::Red), man(Side::Red) });

    expectMoves(generateLegalMoves(board, Side::Black), { single, multi });
    EXPECT_TRUE(isLegalMove(board, Side::Black, single));
    EXPECT_TRUE(isLegalMove(board, Side::Black, multi));
    EXPECT_FALSE(
        isLegalMove(board, Side::Black, makeMove({ at(1, 2), at(3, 4) }, { man(Side::Red) })));
    EXPECT_FALSE(isLegalMove(board, Side::Black, ordinary(3, 2, 4, 1)));
}

TEST(MandatoryCaptureTest, CaptureIsMandatoryOnlyForTheSideThatHasOne) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 2, 1 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));

    expectMoves(generateLegalMoves(board, Side::Black),
                { makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) }) });
    EXPECT_FALSE(isLegalMove(board, Side::Black, ordinary(2, 1, 3, 0)));

    EXPECT_TRUE(generateCaptures(board, Side::Red).empty());
    expectMoves(generateLegalMoves(board, Side::Red), { ordinary(4, 3, 3, 4) });
    EXPECT_TRUE(isLegalMove(board, Side::Red, ordinary(4, 3, 3, 4)));
    EXPECT_FALSE(isLegalMove(board, Side::Red, ordinary(4, 3, 2, 1)));
}

TEST(MultiJumpGenerationTest, ManCaptureSequenceContinuesUntilNoJumpRemains) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 2, 3 }, man(Side::Red));
    board.setPiece({ 4, 3 }, man(Side::Red));

    const Move complete =
        makeMove({ at(1, 2), at(3, 4), at(5, 2) }, { man(Side::Red), man(Side::Red) });
    const std::vector<Move> sequences = generateCaptureSequences(board, Side::Black, at(1, 2));

    ASSERT_EQ(sequences.size(), 1u);
    EXPECT_EQ(sequences.front().from, at(1, 2));
    EXPECT_EQ(sequences.front().to(), at(5, 2));
    EXPECT_TRUE(sequences.front().isCapture());
    EXPECT_FALSE(sequences.front().promoted);
    expectMoves(sequences, { complete });
    expectMoves(generateCaptures(board, Side::Black), { complete });
    EXPECT_TRUE(isCaptureMoveValid(board, Side::Black, complete));
    EXPECT_TRUE(isLegalMove(board, Side::Black, complete));

    const Move prefix = makeMove({ at(1, 2), at(3, 4) }, { man(Side::Red) });
    EXPECT_FALSE(isCaptureMoveValid(board, Side::Black, prefix));
    EXPECT_FALSE(isLegalMove(board, Side::Black, prefix));
    EXPECT_FALSE(isLegalMove(board, Side::Black, ordinary(1, 2, 2, 1)));
}

TEST(MultiJumpGenerationTest, RedManCaptureSequenceContinuesUpward) {
    Board board;
    board.setPiece({ 6, 5 }, man(Side::Red));
    board.setPiece({ 5, 4 }, man(Side::Black));
    board.setPiece({ 3, 4 }, man(Side::Black));

    const Move complete =
        makeMove({ at(6, 5), at(4, 3), at(2, 5) }, { man(Side::Black), man(Side::Black) });
    expectMoves(generateCaptureSequences(board, Side::Red, at(6, 5)), { complete });
    EXPECT_TRUE(isLegalMove(board, Side::Red, complete));
    EXPECT_FALSE(
        isLegalMove(board, Side::Red, makeMove({ at(6, 5), at(4, 3) }, { man(Side::Black) })));
}

TEST(MultiJumpGenerationTest, BranchingManSequencesProduceEveryCompleteTurn) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 2, 1 }, man(Side::Red));
    board.setPiece({ 2, 3 }, man(Side::Red));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 4, 5 }, man(Side::Red));

    const Move shortBranch = makeMove({ at(1, 2), at(3, 0) }, { man(Side::Red) });
    const Move leftBranch =
        makeMove({ at(1, 2), at(3, 4), at(5, 2) }, { man(Side::Red), man(Side::Red) });
    const Move rightBranch =
        makeMove({ at(1, 2), at(3, 4), at(5, 6) }, { man(Side::Red), man(Side::Red) });

    const std::vector<Move> sequences = generateCaptureSequences(board, Side::Black, at(1, 2));
    expectMoves(sequences, { shortBranch, leftBranch, rightBranch });

    EXPECT_TRUE(isLegalMove(board, Side::Black, shortBranch));
    EXPECT_TRUE(isLegalMove(board, Side::Black, leftBranch));
    EXPECT_TRUE(isLegalMove(board, Side::Black, rightBranch));
    EXPECT_FALSE(
        isLegalMove(board, Side::Black, makeMove({ at(1, 2), at(3, 4) }, { man(Side::Red) })));
}

TEST(MultiJumpGenerationTest, BranchingKingSequenceCanChangeDirection) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 4, 5 }, king(Side::Red));
    board.setPiece({ 6, 5 }, man(Side::Red));

    const Move reverseBranch =
        makeMove({ at(3, 2), at(5, 4), at(3, 6) }, { man(Side::Red), king(Side::Red) });
    const Move forwardBranch =
        makeMove({ at(3, 2), at(5, 4), at(7, 6) }, { man(Side::Red), man(Side::Red) });

    const std::vector<Move> sequences = generateCaptureSequences(board, Side::Black, at(3, 2));
    expectMoves(sequences, { reverseBranch, forwardBranch });
    EXPECT_FALSE(
        isLegalMove(board, Side::Black, makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) })));
}

TEST(MultiJumpGenerationTest, SelectedPieceGeneratesOnlyItsOwnSequences) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 5, 6 }, king(Side::Black));
    board.setPiece({ 2, 3 }, man(Side::Red));
    board.setPiece({ 6, 5 }, man(Side::Red));

    const Move manCapture = makeMove({ at(1, 2), at(3, 4) }, { man(Side::Red) });
    const Move kingCapture = makeMove({ at(5, 6), at(7, 4) }, { man(Side::Red) });

    expectMoves(generateCaptureSequences(board, Side::Black, at(1, 2)), { manCapture });
    expectMoves(generateCaptureSequences(board, Side::Black, at(5, 6)), { kingCapture });
    expectMoves(generateCaptures(board, Side::Black), { manCapture, kingCapture });
}

TEST(MultiJumpGenerationTest, SelectedPieceReturnsEmptyForInvalidSelection) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 2, 3 }, man(Side::Red));

    EXPECT_TRUE(generateCaptureSequences(board, Side::Black, at(0, 1)).empty());
    EXPECT_TRUE(generateCaptureSequences(board, Side::Black, at(0, 0)).empty());
    EXPECT_TRUE(generateCaptureSequences(board, Side::Black, at(-1, 0)).empty());
    EXPECT_TRUE(generateCaptureSequences(board, Side::Black, at(8, 1)).empty());
    EXPECT_TRUE(generateCaptureSequences(board, Side::Red, at(1, 2)).empty());
}

TEST(MultiJumpApplyTest, ManMultiJumpRemovesAllCapturedPieces) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 2, 1 }, man(Side::Red));
    board.setPiece({ 2, 3 }, man(Side::Red));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 4, 5 }, man(Side::Red));
    const Board before = board;
    const Move move =
        makeMove({ at(1, 2), at(3, 4), at(5, 2) }, { man(Side::Red), man(Side::Red) });

    const Board after = applyMove(board, move);

    EXPECT_FALSE(after.pieceAt({ 1, 2 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 3, 4 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 2, 3 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 4, 3 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 5, 2 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 5, 2 }), man(Side::Black));
    ASSERT_TRUE(after.pieceAt({ 2, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 2, 1 }), man(Side::Red));
    ASSERT_TRUE(after.pieceAt({ 4, 5 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 4, 5 }), man(Side::Red));
    EXPECT_EQ(after.countPieces(Side::Black), 1);
    EXPECT_EQ(after.countPieces(Side::Red), 2);
    EXPECT_EQ(board, before);
}

TEST(MultiJumpApplyTest, KingMultiJumpRemovesEachCapturedPieceIncludingKings) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 4, 5 }, king(Side::Red));
    board.setPiece({ 6, 5 }, man(Side::Red));
    const Board before = board;

    const Move reverseBranch =
        makeMove({ at(3, 2), at(5, 4), at(3, 6) }, { man(Side::Red), king(Side::Red) });
    const Board afterReverse = applyMove(board, reverseBranch);
    EXPECT_FALSE(afterReverse.pieceAt({ 3, 2 }).has_value());
    EXPECT_FALSE(afterReverse.pieceAt({ 4, 3 }).has_value());
    EXPECT_FALSE(afterReverse.pieceAt({ 5, 4 }).has_value());
    EXPECT_FALSE(afterReverse.pieceAt({ 4, 5 }).has_value());
    ASSERT_TRUE(afterReverse.pieceAt({ 3, 6 }).has_value());
    EXPECT_EQ(*afterReverse.pieceAt({ 3, 6 }), king(Side::Black));
    ASSERT_TRUE(afterReverse.pieceAt({ 6, 5 }).has_value());
    EXPECT_EQ(*afterReverse.pieceAt({ 6, 5 }), man(Side::Red));
    EXPECT_EQ(afterReverse.countPieces(Side::Black), 1);
    EXPECT_EQ(afterReverse.countPieces(Side::Red), 1);

    const Move forwardBranch =
        makeMove({ at(3, 2), at(5, 4), at(7, 6) }, { man(Side::Red), man(Side::Red) });
    const Board afterForward = applyMove(board, forwardBranch);
    EXPECT_FALSE(afterForward.pieceAt({ 3, 2 }).has_value());
    EXPECT_FALSE(afterForward.pieceAt({ 4, 3 }).has_value());
    EXPECT_FALSE(afterForward.pieceAt({ 5, 4 }).has_value());
    EXPECT_FALSE(afterForward.pieceAt({ 6, 5 }).has_value());
    ASSERT_TRUE(afterForward.pieceAt({ 7, 6 }).has_value());
    EXPECT_EQ(*afterForward.pieceAt({ 7, 6 }), king(Side::Black));
    ASSERT_TRUE(afterForward.pieceAt({ 4, 5 }).has_value());
    EXPECT_EQ(*afterForward.pieceAt({ 4, 5 }), king(Side::Red));
    EXPECT_EQ(afterForward.countPieces(Side::Black), 1);
    EXPECT_EQ(afterForward.countPieces(Side::Red), 1);
    EXPECT_EQ(board, before);
}

TEST(MultiJumpGenerationTest, KingContinuesAfterLandingOnBackRank) {
    Board board;
    board.setPiece({ 5, 2 }, king(Side::Black));
    board.setPiece({ 6, 3 }, man(Side::Red));
    board.setPiece({ 6, 5 }, man(Side::Red));

    const Move complete =
        makeMove({ at(5, 2), at(7, 4), at(5, 6) }, { man(Side::Red), man(Side::Red) });
    expectMoves(generateCaptureSequences(board, Side::Black, at(5, 2)), { complete });
    EXPECT_FALSE(complete.promoted);
}

TEST(PromotionEndsCaptureTurnTest, BlackManStopsOnPromotionEvenWithKingCaptureAvailable) {
    Board board;
    board.setPiece({ 5, 2 }, man(Side::Black));
    board.setPiece({ 6, 3 }, man(Side::Red));
    board.setPiece({ 6, 5 }, man(Side::Red));

    const Move promotingJump = makeMove({ at(5, 2), at(7, 4) }, { man(Side::Red) }, true);
    expectMoves(generateCaptureSequences(board, Side::Black, at(5, 2)), { promotingJump });
    expectMoves(generateCaptures(board, Side::Black), { promotingJump });
    EXPECT_TRUE(isLegalMove(board, Side::Black, promotingJump));
    EXPECT_FALSE(isLegalMove(board, Side::Black,
                             makeMove({ at(5, 2), at(7, 4) }, { man(Side::Red) }, false)));

    const Board after = applyMove(board, promotingJump);
    EXPECT_FALSE(after.pieceAt({ 5, 2 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 6, 3 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 7, 4 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 7, 4 }), king(Side::Black));
    ASSERT_TRUE(after.pieceAt({ 6, 5 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 6, 5 }), man(Side::Red));
    EXPECT_EQ(after.countPieces(Side::Black), 1);
    EXPECT_EQ(after.countPieces(Side::Red), 1);
}

TEST(PromotionEndsCaptureTurnTest, RedManStopsOnPromotionEvenWithKingCaptureAvailable) {
    Board board;
    board.setPiece({ 2, 5 }, man(Side::Red));
    board.setPiece({ 1, 4 }, man(Side::Black));
    board.setPiece({ 1, 2 }, man(Side::Black));

    const Move promotingJump = makeMove({ at(2, 5), at(0, 3) }, { man(Side::Black) }, true);
    expectMoves(generateCaptureSequences(board, Side::Red, at(2, 5)), { promotingJump });
    expectMoves(generateCaptures(board, Side::Red), { promotingJump });
    EXPECT_TRUE(isLegalMove(board, Side::Red, promotingJump));

    const Board after = applyMove(board, promotingJump);
    EXPECT_FALSE(after.pieceAt({ 2, 5 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 1, 4 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 0, 3 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 0, 3 }), king(Side::Red));
    ASSERT_TRUE(after.pieceAt({ 1, 2 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 1, 2 }), man(Side::Black));
    EXPECT_EQ(after.countPieces(Side::Red), 1);
    EXPECT_EQ(after.countPieces(Side::Black), 1);
}

TEST(PromotionEndsCaptureTurnTest, ManChainStopsOnPromotionAndDoesNotContinueAsKing) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 2, 3 }, man(Side::Red));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 6, 3 }, man(Side::Red));
    board.setPiece({ 6, 5 }, man(Side::Red));
    const Board before = board;

    const Move complete = makeMove({ at(1, 2), at(3, 4), at(5, 2), at(7, 4) },
                                   { man(Side::Red), man(Side::Red), man(Side::Red) }, true);
    expectMoves(generateCaptureSequences(board, Side::Black, at(1, 2)), { complete });
    expectMoves(generateLegalMoves(board, Side::Black), { complete });
    EXPECT_TRUE(isLegalMove(board, Side::Black, complete));

    const Board after = applyMove(board, complete);
    EXPECT_FALSE(after.pieceAt({ 1, 2 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 3, 4 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 5, 2 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 2, 3 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 4, 3 }).has_value());
    EXPECT_FALSE(after.pieceAt({ 6, 3 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 7, 4 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 7, 4 }), king(Side::Black));
    ASSERT_TRUE(after.pieceAt({ 6, 5 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 6, 5 }), man(Side::Red));
    EXPECT_EQ(after.countPieces(Side::Black), 1);
    EXPECT_EQ(after.countPieces(Side::Red), 1);
    EXPECT_EQ(board, before);
}

}  // namespace
namespace {

TEST(CapturedSquareTest, IsTheMidpointInEveryDirection) {
    EXPECT_EQ(capturedSquare(at(2, 1), at(4, 3)), at(3, 2));
    EXPECT_EQ(capturedSquare(at(4, 3), at(2, 1)), at(3, 2));
    EXPECT_EQ(capturedSquare(at(2, 3), at(4, 1)), at(3, 2));
    EXPECT_EQ(capturedSquare(at(4, 1), at(2, 3)), at(3, 2));
}

TEST(KingLoopTest, SequenceReturnsToOriginAndNeverJumpsAPieceTwice) {
    Board board;
    board.setPiece(at(3, 2), king(Side::Black));
    board.setPiece(at(4, 3), man(Side::Red));
    board.setPiece(at(4, 5), man(Side::Red));
    board.setPiece(at(2, 5), man(Side::Red));
    board.setPiece(at(2, 3), man(Side::Red));

    const std::vector<Move> sequences = generateCaptureSequences(board, Side::Black, at(3, 2));

    // Both directions around the diamond capture all four men and end back on the origin.
    ASSERT_EQ(sequences.size(), 2u);
    for (const Move& sequence : sequences) {
        EXPECT_EQ(sequence.captured.size(), 4u);
        EXPECT_EQ(sequence.to(), at(3, 2));
    }
    EXPECT_EQ(applyMove(board, sequences.front()).countPieces(Side::Red), 0);
}

}  // namespace

}  // namespace checkers
