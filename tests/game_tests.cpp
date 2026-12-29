#include <gtest/gtest.h>

#include <utility>
#include <vector>

#include "game/board.h"
#include "game/game.h"
#include "game/rules.h"

namespace checkers {
namespace {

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

TEST(GameTest, NewGameStartsWithStandardPositionAndBlackToMove) {
    Game game;

    EXPECT_EQ(game.board(), Board::startingPosition());
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.legalMoves(), generateLegalMoves(Board::startingPosition(), Side::Black));
}

TEST(GameTest, CustomPositionUsesRequestedSideToMove) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 5 }, man(Side::Red));

    Game game(board, Side::Red);

    EXPECT_EQ(game.board(), board);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.legalMoves(), generateLegalMoves(board, Side::Red));
    EXPECT_FALSE(game.isLegalMove(ordinary(3, 2, 4, 1)));
    EXPECT_TRUE(game.isLegalMove(ordinary(4, 5, 3, 4)));
}

TEST(GameTest, LegalMovesUpdateBoardAndAlternateTurns) {
    Game game;
    const Board initial = game.board();
    const Move blackMove = ordinary(2, 1, 3, 0);

    EXPECT_TRUE(game.isLegalMove(blackMove));
    EXPECT_TRUE(game.playMove(blackMove));

    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.board(), applyMove(initial, blackMove));
    EXPECT_FALSE(game.board().pieceAt({ 2, 1 }).has_value());
    ASSERT_TRUE(game.board().pieceAt({ 3, 0 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 3, 0 }), man(Side::Black));
    EXPECT_FALSE(game.isLegalMove(blackMove));

    const Move redMove = ordinary(5, 0, 4, 1);
    EXPECT_TRUE(game.isLegalMove(redMove));
    EXPECT_TRUE(game.playMove(redMove));

    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_FALSE(game.board().pieceAt({ 5, 0 }).has_value());
    ASSERT_TRUE(game.board().pieceAt({ 4, 1 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 4, 1 }), man(Side::Red));
}

TEST(GameTest, IllegalMoveIsRejectedWithoutChangingState) {
    Game game;
    const Board before = game.board();
    const Move wrongSideMove = ordinary(5, 0, 4, 1);
    const Move invalidMove = ordinary(2, 1, 5, 4);

    EXPECT_FALSE(game.isLegalMove(wrongSideMove));
    EXPECT_FALSE(game.playMove(wrongSideMove));
    EXPECT_EQ(game.board(), before);
    EXPECT_EQ(game.sideToMove(), Side::Black);

    EXPECT_FALSE(game.isLegalMove(invalidMove));
    EXPECT_FALSE(game.playMove(invalidMove));
    EXPECT_EQ(game.board(), before);
    EXPECT_EQ(game.sideToMove(), Side::Black);
}

TEST(GameTest, MultiJumpTurnAlternatesSideOnceAndAppliesWholeSequence) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 2, 3 }, man(Side::Red));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 6, 7 }, man(Side::Red));
    const Board before = board;
    Game game(board, Side::Black);

    const Move complete =
        makeMove({ at(1, 2), at(3, 4), at(5, 2) }, { man(Side::Red), man(Side::Red) });
    const Move prefix = makeMove({ at(1, 2), at(3, 4) }, { man(Side::Red) });

    ASSERT_EQ(game.legalMoves().size(), 1u);
    EXPECT_EQ(game.legalMoves().front(), complete);
    EXPECT_FALSE(game.isLegalMove(prefix));
    EXPECT_FALSE(game.playMove(prefix));
    EXPECT_EQ(game.board(), before);
    EXPECT_EQ(game.sideToMove(), Side::Black);

    EXPECT_TRUE(game.playMove(complete));

    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.board(), applyMove(board, complete));
    EXPECT_EQ(game.board().countPieces(Side::Black), 1);
    EXPECT_EQ(game.board().countPieces(Side::Red), 1);
    ASSERT_EQ(game.legalMoves().size(), 1u);
    EXPECT_TRUE(game.isLegalMove(ordinary(6, 7, 5, 6)));
}

TEST(GameTest, CaptureRemovingLastPieceWinsByNoPieces) {
    Board board;
    board.setPiece({ 5, 2 }, man(Side::Black));
    board.setPiece({ 6, 3 }, man(Side::Red));
    Game game(board, Side::Black);
    const Move capture = makeMove({ at(5, 2), at(7, 4) }, { man(Side::Red) }, true);

    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_TRUE(game.playMove(capture));

    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.status(), GameStatus::BlackWins);
    EXPECT_EQ(game.board().countPieces(Side::Red), 0);
    EXPECT_EQ(game.board().countPieces(Side::Black), 1);
    ASSERT_TRUE(game.board().pieceAt({ 7, 4 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 7, 4 }), king(Side::Black));
    EXPECT_TRUE(game.legalMoves().empty());

    const Board after = game.board();
    EXPECT_FALSE(game.isLegalMove(capture));
    EXPECT_FALSE(game.playMove(capture));
    EXPECT_EQ(game.board(), after);
    EXPECT_EQ(game.sideToMove(), Side::Red);
}

TEST(GameTest, NoPiecesWinsForTheOtherSide) {
    Board blackOnly;
    blackOnly.setPiece({ 4, 3 }, man(Side::Black));

    Game blackToMove(blackOnly, Side::Black);
    EXPECT_EQ(blackToMove.status(), GameStatus::BlackWins);
    EXPECT_TRUE(blackToMove.legalMoves().empty());
    EXPECT_FALSE(blackToMove.isLegalMove(ordinary(4, 3, 5, 2)));
    EXPECT_FALSE(blackToMove.playMove(ordinary(4, 3, 5, 2)));
    EXPECT_EQ(blackToMove.board(), blackOnly);
    EXPECT_EQ(blackToMove.sideToMove(), Side::Black);

    Game redToMove(blackOnly, Side::Red);
    EXPECT_EQ(redToMove.status(), GameStatus::BlackWins);
    EXPECT_TRUE(redToMove.legalMoves().empty());

    Board redOnly;
    redOnly.setPiece({ 3, 4 }, man(Side::Red));

    Game redSideToMove(redOnly, Side::Red);
    EXPECT_EQ(redSideToMove.status(), GameStatus::RedWins);
    EXPECT_TRUE(redSideToMove.legalMoves().empty());

    Game blackSideToMove(redOnly, Side::Black);
    EXPECT_EQ(blackSideToMove.status(), GameStatus::RedWins);
    EXPECT_TRUE(blackSideToMove.legalMoves().empty());
}

TEST(GameTest, NoLegalMovesWinsForTheOpponent) {
    Board blackStuck;
    blackStuck.setPiece({ 0, 1 }, man(Side::Black));
    blackStuck.setPiece({ 1, 0 }, man(Side::Red));
    blackStuck.setPiece({ 1, 2 }, man(Side::Red));
    blackStuck.setPiece({ 2, 3 }, man(Side::Red));

    Game blackGame(blackStuck, Side::Black);
    EXPECT_EQ(blackGame.status(), GameStatus::RedWins);
    EXPECT_TRUE(blackGame.legalMoves().empty());
    EXPECT_FALSE(blackGame.playMove(ordinary(0, 1, 1, 0)));
    EXPECT_EQ(blackGame.board(), blackStuck);
    EXPECT_EQ(blackGame.sideToMove(), Side::Black);

    Board redStuck;
    redStuck.setPiece({ 7, 6 }, man(Side::Red));
    redStuck.setPiece({ 6, 5 }, man(Side::Black));
    redStuck.setPiece({ 6, 7 }, man(Side::Black));
    redStuck.setPiece({ 5, 4 }, man(Side::Black));

    Game redGame(redStuck, Side::Red);
    EXPECT_EQ(redGame.status(), GameStatus::BlackWins);
    EXPECT_TRUE(redGame.legalMoves().empty());
    EXPECT_FALSE(redGame.playMove(ordinary(7, 6, 6, 5)));
    EXPECT_EQ(redGame.board(), redStuck);
    EXPECT_EQ(redGame.sideToMove(), Side::Red);
}

TEST(GameTest, MoveLeavingOpponentWithoutLegalMovesWins) {
    Board board;
    board.setPiece({ 2, 7 }, man(Side::Black));
    board.setPiece({ 0, 1 }, man(Side::Red));
    Game game(board, Side::Black);

    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    ASSERT_EQ(game.legalMoves().size(), 1u);
    EXPECT_TRUE(game.playMove(ordinary(2, 7, 3, 6)));

    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.status(), GameStatus::BlackWins);
    EXPECT_TRUE(game.legalMoves().empty());

    const Board after = game.board();
    EXPECT_FALSE(game.playMove(ordinary(0, 1, -1, 0)));
    EXPECT_EQ(game.board(), after);
    EXPECT_EQ(game.sideToMove(), Side::Red);
}

}  // namespace
}  // namespace checkers
