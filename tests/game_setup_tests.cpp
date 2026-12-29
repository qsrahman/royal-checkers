#include <gtest/gtest.h>

#include "ui/game_setup.h"

namespace checkers {
namespace {

GameSetup computerPlays(Side side) {
    GameSetup setup;
    setup.computer = ComputerOpponent{ side, Difficulty::Easy };
    return setup;
}

// Plays the first legal turn `count` times.
void playTurns(Game& game, int count) {
    for (int i = 0; i < count; ++i) {
        ASSERT_TRUE(game.playMove(game.legalMoves().front()));
    }
}

TEST(GameSetupTest, KnowsWhoTheComputerIsAndWhenItIsToMove) {
    const GameSetup twoPlayers;
    const GameSetup vsComputer = computerPlays(Side::Red);
    Game game;

    EXPECT_FALSE(twoPlayers.isComputer(Side::Red));
    EXPECT_FALSE(twoPlayers.isComputerTurn(game));
    EXPECT_FALSE(vsComputer.isComputerTurn(game));  // Black moves first

    playTurns(game, 1);
    EXPECT_TRUE(vsComputer.isComputerTurn(game));
    EXPECT_FALSE(twoPlayers.isComputerTurn(game));
}

TEST(GameSetupTest, ItIsNeverTheComputersTurnOnceTheGameIsOver) {
    Board board;
    board.setPiece(Square{ 2, 1 }, Piece{ Side::Black, PieceType::Man });
    const Game game(board, Side::Red);  // Red has no pieces: over
    ASSERT_NE(game.status(), GameStatus::Ongoing);
    EXPECT_FALSE(computerPlays(Side::Red).isComputerTurn(game));
}

TEST(GameSetupTest, TwoPlayerUndoAndRedoStepOneTurnAtATime) {
    const GameSetup setup;
    Game game;
    playTurns(game, 3);

    EXPECT_TRUE(undoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 2u);
    EXPECT_TRUE(redoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 3u);
    EXPECT_FALSE(redoTurns(game, setup));

    Game fresh;
    EXPECT_FALSE(canUndoTurns(fresh, setup));
    EXPECT_FALSE(undoTurns(fresh, setup));
}

TEST(GameSetupTest, UndoTakesBackTheComputersReplyAndTheHumansTurnTogether) {
    const GameSetup setup = computerPlays(Side::Red);
    Game game;
    playTurns(game, 4);  // Black, Red, Black, Red

    ASSERT_TRUE(undoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 2u);
    EXPECT_EQ(game.sideToMove(), Side::Black);  // the human is on the move again

    ASSERT_TRUE(redoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 4u);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_FALSE(game.canRedo());
}

TEST(GameSetupTest, UndoWhileTheComputerIsThinkingTakesBackOnlyTheHumansTurn) {
    const GameSetup setup = computerPlays(Side::Red);
    Game game;
    playTurns(game, 3);  // Black, Red, Black: the computer is to move
    ASSERT_TRUE(setup.isComputerTurn(game));

    ASSERT_TRUE(undoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 2u);
    EXPECT_EQ(game.sideToMove(), Side::Black);

    // Redo brings back the human's turn only; the computer has to search again.
    ASSERT_TRUE(redoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 3u);
    EXPECT_TRUE(setup.isComputerTurn(game));
}

TEST(GameSetupTest, WhenTheComputerPlaysBlackItsOpeningTurnIsNotUndoneAlone) {
    const GameSetup setup = computerPlays(Side::Black);
    Game game;
    EXPECT_FALSE(canUndoTurns(game, setup));

    playTurns(game, 1);  // the computer's opening turn
    EXPECT_FALSE(canUndoTurns(game, setup));
    EXPECT_FALSE(undoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 1u);

    playTurns(game, 2);  // human (Red), computer (Black)
    ASSERT_TRUE(undoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 1u);
    EXPECT_EQ(game.sideToMove(), Side::Red);

    ASSERT_TRUE(redoTurns(game, setup));
    EXPECT_EQ(game.moveHistory().size(), 3u);
    EXPECT_EQ(game.sideToMove(), Side::Red);
}

TEST(GameSetupTest, UndoWorksAfterTheGameEnds) {
    // Black to move wins by capturing Red's only piece; the computer plays Red.
    Board board;
    board.setPiece(Square{ 2, 1 }, Piece{ Side::Black, PieceType::Man });
    board.setPiece(Square{ 3, 2 }, Piece{ Side::Red, PieceType::Man });
    Game game(board, Side::Black);
    const GameSetup setup = computerPlays(Side::Red);

    playTurns(game, 1);
    ASSERT_EQ(game.status(), GameStatus::BlackWins);

    ASSERT_TRUE(undoTurns(game, setup));
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_TRUE(redoTurns(game, setup));
    EXPECT_EQ(game.status(), GameStatus::BlackWins);
}

}  // namespace
}  // namespace checkers
