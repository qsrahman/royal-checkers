#include <gtest/gtest.h>

#include "game/game.h"
#include "ui/game_text.h"

namespace checkers {
namespace {

Move makeMove(std::vector<Square> path, std::vector<Piece> captured = {}) {
    Move move;
    move.from = path.front();
    move.landings.assign(path.begin() + 1, path.end());
    move.captured = std::move(captured);
    return move;
}

TEST(GameTextTest, NamesEachDifficulty) {
    EXPECT_STREQ(difficultyName(Difficulty::Easy), "Easy");
    EXPECT_STREQ(difficultyName(Difficulty::Medium), "Medium");
    EXPECT_STREQ(difficultyName(Difficulty::Hard), "Hard");
}

TEST(GameTextTest, DescribesEachEndReason) {
    EXPECT_EQ(describeEndReason(Game()), "");

    Board board;
    board.setPiece({ 2, 1 }, Piece{ Side::Black, PieceType::Man });
    EXPECT_EQ(describeEndReason(Game(board, Side::Black)), "Red has no pieces left");

    Board blocked;
    blocked.setPiece({ 7, 0 }, Piece{ Side::Red, PieceType::Man });
    blocked.setPiece({ 6, 1 }, Piece{ Side::Black, PieceType::Man });
    blocked.setPiece({ 5, 2 }, Piece{ Side::Black, PieceType::Man });
    EXPECT_EQ(describeEndReason(Game(blocked, Side::Red)), "Red has no legal moves");

    Board kings;
    kings.setPiece({ 0, 1 }, Piece{ Side::Black, PieceType::King });
    kings.setPiece({ 7, 0 }, Piece{ Side::Red, PieceType::King });
    EXPECT_EQ(describeEndReason(Game(kings, Side::Black, 80)),
              "40 moves each without a capture or crowning");
}

TEST(GameTextTest, NamesTheSides) {
    EXPECT_STREQ(sideName(Side::Black), "Black");
    EXPECT_STREQ(sideName(Side::Red), "Red");
}

TEST(GameTextTest, SquareNumbersRunOneToThirtyTwoFromBlacksSide) {
    EXPECT_EQ(squareNumber({ 0, 1 }), 1);
    EXPECT_EQ(squareNumber({ 0, 7 }), 4);
    EXPECT_EQ(squareNumber({ 1, 0 }), 5);
    EXPECT_EQ(squareNumber({ 3, 2 }), 14);
    EXPECT_EQ(squareNumber({ 7, 6 }), 32);

    int playable = 0;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const int number = squareNumber({ row, col });
            if (isPlayableSquare({ row, col })) {
                ++playable;
                EXPECT_GE(number, 1);
                EXPECT_LE(number, 32);
            } else {
                EXPECT_EQ(number, 0);
            }
        }
    }
    EXPECT_EQ(playable, 32);
}

TEST(GameTextTest, DescribesOrdinaryCaptureAndMultiJumpMoves) {
    const Piece red{ Side::Red, PieceType::Man };
    EXPECT_EQ(describeMove(makeMove({ { 2, 1 }, { 3, 2 } })), "9-14");
    EXPECT_EQ(describeMove(makeMove({ { 3, 2 }, { 5, 4 } }, { red })), "14x23");
    EXPECT_EQ(describeMove(makeMove({ { 2, 1 }, { 4, 3 }, { 6, 5 } }, { red, red })), "9x18x27");
}

TEST(GameTextTest, CountsPiecesCapturedFromTheBoard) {
    Board board = Board::startingPosition();
    EXPECT_EQ(piecesCapturedBy(board, Side::Black), 0);
    EXPECT_EQ(piecesCapturedBy(board, Side::Red), 0);

    board.clearSquare({ 5, 0 });
    board.clearSquare({ 5, 2 });
    board.clearSquare({ 0, 1 });
    EXPECT_EQ(piecesCapturedBy(board, Side::Black), 2);
    EXPECT_EQ(piecesCapturedBy(board, Side::Red), 1);
}

void playFirstLegalMoves(Game& game, int count) {
    for (int i = 0; i < count; ++i) {
        ASSERT_TRUE(game.playMove(game.legalMoves().front()));
    }
}

TEST(GameTextTest, PairsTurnsIntoRowsOfFullMoves) {
    Game game;
    EXPECT_TRUE(describeHistory(game).empty());

    playFirstLegalMoves(game, 3);
    const std::vector<HistoryRow> rows = describeHistory(game);
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_EQ(rows[0].number, "1.");
    EXPECT_FALSE(rows[0].black.empty());
    EXPECT_FALSE(rows[0].red.empty());
    EXPECT_EQ(rows[1].number, "2.");
    EXPECT_FALSE(rows[1].black.empty());
    EXPECT_TRUE(rows[1].red.empty());  // Red has not replied yet.
}

TEST(GameTextTest, HistoryOfAGameThatStartsWithRedHasAnEmptyBlackCell) {
    Game game(Board::startingPosition(), Side::Red);
    playFirstLegalMoves(game, 2);
    const std::vector<HistoryRow> rows = describeHistory(game);
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_TRUE(rows[0].black.empty());
    EXPECT_FALSE(rows[0].red.empty());
    EXPECT_FALSE(rows[1].black.empty());
    EXPECT_TRUE(rows[1].red.empty());
}

TEST(GameTextTest, HistoryStopsAtTheCurrentTurnAfterUndo) {
    Game game;
    playFirstLegalMoves(game, 2);
    ASSERT_TRUE(game.undo());
    const std::vector<HistoryRow> rows = describeHistory(game);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_TRUE(rows[0].red.empty());
}

Game blackHasWon() {
    Board board;
    board.setPiece({ 2, 1 }, Piece{ Side::Black, PieceType::Man });
    return Game(board, Side::Black);
}

Game drawnByNoProgress() {
    Board kings;
    kings.setPiece({ 0, 1 }, Piece{ Side::Black, PieceType::King });
    kings.setPiece({ 7, 0 }, Piece{ Side::Red, PieceType::King });
    return Game(kings, Side::Black, 80);
}

TEST(GameTextTest, StatusSideIsTheMoverTheWinnerOrNoneForADraw) {
    Game game;
    EXPECT_EQ(statusSide(game), Side::Black);
    playFirstLegalMoves(game, 1);
    EXPECT_EQ(statusSide(game), Side::Red);

    EXPECT_EQ(statusSide(blackHasWon()), Side::Black);
    EXPECT_EQ(statusSide(drawnByNoProgress()), std::nullopt);
}

StatusOptions namedPlayers() {
    StatusOptions options;
    options.blackName = "Ada";
    options.redName = "Computer (Medium)";
    return options;
}

TEST(GameTextTest, StatusNamesThePlayerToMoveWithOrWithoutTheColor) {
    const GameSetup twoPlayers;
    StatusOptions options = namedPlayers();
    EXPECT_EQ(describeStatus(Game(), twoPlayers, options), "Ada (Black) to move");
    options.withColour = false;
    EXPECT_EQ(describeStatus(Game(), twoPlayers, options), "Ada to move");
}

TEST(GameTextTest, StatusSaysWhenTheComputerIsThinking) {
    GameSetup vsComputer;
    vsComputer.computer = ComputerOpponent{ Side::Red, Difficulty::Medium };
    Game game;
    playFirstLegalMoves(game, 1);

    StatusOptions options = namedPlayers();
    EXPECT_EQ(describeStatus(game, vsComputer, options),
              "Computer (Medium) as Red is thinking\xE2\x80\xA6");
    options.withColour = false;
    EXPECT_EQ(describeStatus(game, vsComputer, options),
              "Computer (Medium) is thinking\xE2\x80\xA6");
}

TEST(GameTextTest, StatusAddsWhatTheMoverMustDo) {
    const GameSetup twoPlayers;
    StatusOptions options = namedPlayers();
    options.mustCapture = true;
    EXPECT_EQ(describeStatus(Game(), twoPlayers, options), "Ada (Black) to move: capture required");
    // A jump under way takes precedence over the capture reminder.
    options.midJump = true;
    EXPECT_EQ(describeStatus(Game(), twoPlayers, options),
              "Ada (Black) to move: continue the jump");
}

TEST(GameTextTest, StatusOfAFinishedGameGivesTheResultAndTheReason) {
    const GameSetup twoPlayers;
    const StatusOptions options = namedPlayers();
    EXPECT_EQ(describeStatus(blackHasWon(), twoPlayers, options),
              "Ada (Black) wins\nRed has no pieces left");
    EXPECT_EQ(describeStatus(drawnByNoProgress(), twoPlayers, options),
              "Draw\n40 moves each without a capture or crowning");
}

}  // namespace
}  // namespace checkers
