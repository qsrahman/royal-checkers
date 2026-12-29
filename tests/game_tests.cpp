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

const std::vector<Square> kTopCycle = {
    { 0, 1 }, { 1, 2 }, { 0, 3 }, { 1, 4 }, { 0, 5 }, { 1, 6 }, { 2, 7 },
    { 3, 6 }, { 2, 5 }, { 3, 4 }, { 2, 3 }, { 3, 2 }, { 2, 1 }, { 1, 0 },
};

const std::vector<Square> kBottomCycle = {
    { 7, 2 }, { 6, 3 }, { 7, 4 }, { 6, 5 }, { 5, 6 }, { 4, 5 },
    { 5, 4 }, { 4, 3 }, { 5, 2 }, { 4, 1 }, { 5, 0 }, { 6, 1 },
};

Move cycleMove(const std::vector<Square>& cycle, std::size_t index) {
    return makeMove({ cycle[index], cycle[(index + 1) % cycle.size()] });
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

TEST(GameTest, CaptureRequiredFollowsTheLegalTurns) {
    EXPECT_FALSE(Game().captureRequired());

    Board board;
    board.setPiece(at(3, 2), man(Side::Black));
    board.setPiece(at(4, 3), man(Side::Red));
    board.setPiece(at(0, 1), man(Side::Black));
    Game game(board, Side::Black);
    EXPECT_TRUE(game.captureRequired());
    ASSERT_TRUE(game.playMove(makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) })));
    EXPECT_FALSE(game.captureRequired());

    // Not required once the game is over, even if the last position held a capture.
    Board finished;
    finished.setPiece(at(3, 2), man(Side::Black));
    EXPECT_FALSE(Game(finished, Side::Black).captureRequired());
}

TEST(GameTest, LastMoveTracksTheAppliedTurn) {
    Game game;
    EXPECT_EQ(game.lastMove(), nullptr);

    const Move first = makeMove({ at(2, 1), at(3, 2) });
    ASSERT_TRUE(game.playMove(first));
    ASSERT_NE(game.lastMove(), nullptr);
    EXPECT_EQ(*game.lastMove(), first);

    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.lastMove(), nullptr);
    ASSERT_TRUE(game.redo());
    EXPECT_EQ(*game.lastMove(), first);
}

TEST(GameTest, EndReasonDistinguishesEachWayAGameEnds) {
    EXPECT_EQ(Game().endReason(), EndReason::None);

    Board noPieces;
    noPieces.setPiece(at(2, 1), man(Side::Black));
    EXPECT_EQ(Game(noPieces, Side::Black).endReason(), EndReason::NoPieces);

    // Red is blocked in its corner, so it has pieces but no legal move.
    Board blocked;
    blocked.setPiece(at(7, 0), man(Side::Red));
    blocked.setPiece(at(6, 1), man(Side::Black));
    blocked.setPiece(at(5, 2), man(Side::Black));
    const Game noMoves(blocked, Side::Red);
    EXPECT_EQ(noMoves.status(), GameStatus::BlackWins);
    EXPECT_EQ(noMoves.endReason(), EndReason::NoMoves);

    Board kings;
    kings.setPiece(at(0, 1), king(Side::Black));
    kings.setPiece(at(7, 0), king(Side::Red));
    EXPECT_EQ(Game(kings, Side::Black, 80).endReason(), EndReason::NoProgress);
}

TEST(GameTest, EndReasonReportsRepetition) {
    Board board;
    board.setPiece({ 0, 1 }, king(Side::Black));
    board.setPiece({ 7, 6 }, king(Side::Red));
    Game game(board, Side::Black);
    const Move blackOut = makeMove({ at(0, 1), at(1, 0) });
    const Move redOut = makeMove({ at(7, 6), at(6, 7) });
    const Move blackBack = makeMove({ at(1, 0), at(0, 1) });
    const Move redBack = makeMove({ at(6, 7), at(7, 6) });
    for (int cycle = 0; cycle < 2; ++cycle) {
        for (const Move& move : { blackOut, redOut, blackBack, redBack }) {
            ASSERT_TRUE(game.playMove(move));
        }
    }
    EXPECT_EQ(game.endReason(), EndReason::Repetition);
}

TEST(TurnStateTest, ApplyTurnSwitchesSideAndCountsNoProgress) {
    Game game;
    const Move move = game.legalMoves().front();
    const TurnState next = applyTurn(game.turnState(), move);
    EXPECT_EQ(next.sideToMove, Side::Red);
    EXPECT_EQ(next.noProgressPlies, 1);
    EXPECT_EQ(next.board, applyMove(game.board(), move));
}

TEST(TurnStateTest, ApplyTurnResetsCounterOnCapture) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    board.setPiece(at(7, 0), man(Side::Red));
    const TurnState state{ board, Side::Black, 40 };
    std::vector<Move> legal;
    ASSERT_EQ(statusOf(state, legal), GameStatus::Ongoing);
    ASSERT_EQ(legal.size(), 1u);
    EXPECT_EQ(applyTurn(state, legal.front()).noProgressPlies, 0);
}

TEST(TurnStateTest, StatusOfReportsNoProgressDrawAndClearsMoves) {
    Board board;
    board.setPiece(at(0, 1), king(Side::Black));
    board.setPiece(at(7, 0), king(Side::Red));
    std::vector<Move> legal;
    EXPECT_EQ(statusOf(TurnState{ board, Side::Black, 79 }, legal), GameStatus::Ongoing);
    EXPECT_FALSE(legal.empty());
    EXPECT_EQ(statusOf(TurnState{ board, Side::Black, 80 }, legal), GameStatus::Draw);
    EXPECT_TRUE(legal.empty());
}

TEST(GameTest, SeededNoProgressCounterTriggersDrawAfterRemainingPlies) {
    Board board;
    board.setPiece(at(0, 1), king(Side::Black));
    board.setPiece(at(7, 0), king(Side::Red));
    Game game(board, Side::Black, 79);
    EXPECT_EQ(game.turnState().noProgressPlies, 79);
    ASSERT_EQ(game.status(), GameStatus::Ongoing);
    ASSERT_TRUE(game.playMove(game.legalMoves().front()));
    EXPECT_EQ(game.status(), GameStatus::Draw);
    EXPECT_TRUE(game.legalMoves().empty());
    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
}

TEST(PositionKeyTest, IncludesBoardAndSideToMove) {
    Board board;
    board.setPiece({ 4, 3 }, man(Side::Black));
    board.setPiece({ 5, 4 }, man(Side::Red));

    const PositionKey blackToMove{ board, Side::Black };
    EXPECT_EQ(blackToMove, (PositionKey{ board, Side::Black }));
    EXPECT_NE(blackToMove, (PositionKey{ board, Side::Red }));

    Board other = board;
    other.clearSquare({ 5, 4 });
    EXPECT_NE(blackToMove, (PositionKey{ other, Side::Black }));
}

TEST(GameTest, EarlierPositionsAreThoseSinceTheLastCaptureOrPromotion) {
    Board board;
    board.setPiece({ 0, 1 }, king(Side::Black));
    board.setPiece({ 7, 6 }, king(Side::Red));
    Game game(board, Side::Black);
    EXPECT_TRUE(game.earlierPositions().empty());

    ASSERT_TRUE(game.playMove(makeMove({ at(0, 1), at(1, 0) })));
    ASSERT_TRUE(game.playMove(makeMove({ at(7, 6), at(6, 7) })));
    ASSERT_TRUE(game.playMove(makeMove({ at(1, 0), at(0, 1) })));

    // The start, and the positions after one and two plies, oldest first; not the current one.
    const std::vector<PositionKey> earlier = game.earlierPositions();
    ASSERT_EQ(earlier.size(), 3u);
    EXPECT_EQ(earlier[0].board, board);
    EXPECT_EQ(earlier[0].sideToMove, Side::Black);
    EXPECT_EQ(earlier[1].sideToMove, Side::Red);
    EXPECT_EQ(earlier[2].sideToMove, Side::Black);
    EXPECT_EQ(game.sideToMove(), Side::Red);

    // Undo and redo move the window with the current position.
    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.earlierPositions().size(), 2u);
    ASSERT_TRUE(game.redo());
    EXPECT_EQ(game.earlierPositions().size(), 3u);
}

TEST(GameTest, EarlierPositionsStartOverAfterACapture) {
    Board board;
    board.setPiece({ 0, 5 }, king(Side::Black));
    board.setPiece({ 2, 1 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 7, 6 }, king(Side::Red));
    Game game(board, Side::Black);

    ASSERT_TRUE(game.playMove(makeMove({ at(0, 5), at(1, 4) })));
    ASSERT_TRUE(game.playMove(makeMove({ at(7, 6), at(6, 7) })));
    ASSERT_TRUE(game.playMove(makeMove({ at(2, 1), at(3, 2) })));
    EXPECT_EQ(game.earlierPositions().size(), 3u);

    // Red must capture the man that just stepped forward.
    ASSERT_TRUE(game.playMove(makeMove({ at(4, 3), at(2, 1) }, { man(Side::Black) })));
    EXPECT_TRUE(game.earlierPositions().empty());
}

TEST(GameTest, EarlierPositionsNeverExceedTheRecordedHistory) {
    Board board;
    board.setPiece({ 0, 1 }, king(Side::Black));
    board.setPiece({ 7, 6 }, king(Side::Red));
    // A seeded counter says 10 plies passed without progress, but none are recorded.
    const Game game(board, Side::Black, 10);
    EXPECT_TRUE(game.earlierPositions().empty());
}

TEST(GameTest, ThreefoldRepetitionDrawsAndIsTerminal) {
    Board board;
    board.setPiece({ 0, 1 }, king(Side::Black));
    board.setPiece({ 7, 6 }, king(Side::Red));
    Game game(board, Side::Black);

    // The custom initial position is the first occurrence; returning to it after
    // four and eight plies makes it the second and third.
    const Move blackOut = makeMove({ at(0, 1), at(1, 0) });
    const Move redOut = makeMove({ at(7, 6), at(6, 7) });
    const Move blackBack = makeMove({ at(1, 0), at(0, 1) });
    const Move redBack = makeMove({ at(6, 7), at(7, 6) });

    for (int cycle = 0; cycle < 2; ++cycle) {
        ASSERT_TRUE(game.playMove(blackOut));
        EXPECT_EQ(game.status(), GameStatus::Ongoing);
        ASSERT_TRUE(game.playMove(redOut));
        EXPECT_EQ(game.status(), GameStatus::Ongoing);
        ASSERT_TRUE(game.playMove(blackBack));
        EXPECT_EQ(game.status(), GameStatus::Ongoing);
        ASSERT_TRUE(game.playMove(redBack));
        if (cycle == 0) {
            EXPECT_EQ(game.status(), GameStatus::Ongoing);
        }
    }

    EXPECT_EQ(game.status(), GameStatus::Draw);
    EXPECT_TRUE(game.legalMoves().empty());
    EXPECT_FALSE(game.isLegalMove(blackOut));

    const Board before = game.board();
    const Side sideBefore = game.sideToMove();
    EXPECT_FALSE(game.playMove(blackOut));
    EXPECT_EQ(game.board(), before);
    EXPECT_EQ(game.sideToMove(), sideBefore);
}

TEST(GameTest, WinTakesPrecedenceOverNoProgressDrawOnSameTurn) {
    Board board;
    board.setPiece(at(0, 1), king(Side::Black));
    board.setPiece(at(6, 1), man(Side::Black));
    board.setPiece(at(5, 2), man(Side::Black));
    board.setPiece(at(7, 0), man(Side::Red));
    Game game(board, Side::Black, 79);
    ASSERT_EQ(game.status(), GameStatus::Ongoing);

    // The move reaches 80 plies and leaves Red (blocked at its corner) without a move.
    ASSERT_TRUE(game.playMove(makeMove({ at(0, 1), at(1, 0) })));
    EXPECT_EQ(game.turnState().noProgressPlies, 80);
    EXPECT_EQ(game.status(), GameStatus::BlackWins);
}

TEST(GameTest, FortyMoveRuleDrawsAfterEightyNoProgressPlies) {
    Board board;
    board.setPiece(kTopCycle.front(), king(Side::Black));
    board.setPiece(kBottomCycle.front(), king(Side::Red));
    Game game(board, Side::Black);

    std::size_t topIndex = 0;
    std::size_t bottomIndex = 0;
    for (int ply = 0; ply < 80; ++ply) {
        if (ply % 2 == 0) {
            ASSERT_TRUE(game.playMove(cycleMove(kTopCycle, topIndex))) << "ply " << ply;
            topIndex = (topIndex + 1) % kTopCycle.size();
        } else {
            ASSERT_TRUE(game.playMove(cycleMove(kBottomCycle, bottomIndex))) << "ply " << ply;
            bottomIndex = (bottomIndex + 1) % kBottomCycle.size();
        }
        if (ply < 79) {
            EXPECT_EQ(game.status(), GameStatus::Ongoing) << "ply " << ply;
        }
    }

    EXPECT_EQ(game.status(), GameStatus::Draw);
    EXPECT_TRUE(game.legalMoves().empty());

    const Move nextMove = cycleMove(kTopCycle, topIndex);
    EXPECT_FALSE(game.isLegalMove(nextMove));

    const Board before = game.board();
    const Side sideBefore = game.sideToMove();
    EXPECT_FALSE(game.playMove(nextMove));
    EXPECT_EQ(game.board(), before);
    EXPECT_EQ(game.sideToMove(), sideBefore);

    EXPECT_EQ(game.moveHistory().size(), 80u);
    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.moveHistory().size(), 79u);
    EXPECT_TRUE(game.canRedo());

    ASSERT_TRUE(game.redo());
    EXPECT_EQ(game.status(), GameStatus::Draw);
    EXPECT_EQ(game.board(), before);
    EXPECT_EQ(game.sideToMove(), sideBefore);
    EXPECT_EQ(game.moveHistory().size(), 80u);
    EXPECT_FALSE(game.canRedo());
}

TEST(GameTest, CaptureResetsNoProgressCounter) {
    Board board;
    board.setPiece({ 2, 3 }, king(Side::Black));
    board.setPiece({ 1, 2 }, man(Side::Red));
    board.setPiece(kBottomCycle.front(), king(Side::Red));
    Game game(board, Side::Black);

    const Move capture = makeMove({ at(2, 3), at(0, 1) }, { man(Side::Red) });
    ASSERT_TRUE(game.isLegalMove(capture));
    ASSERT_TRUE(game.playMove(capture));
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);

    std::size_t topIndex = 0;
    std::size_t bottomIndex = 0;
    for (int ply = 0; ply < 80; ++ply) {
        if (ply % 2 == 0) {
            ASSERT_TRUE(game.playMove(cycleMove(kBottomCycle, bottomIndex))) << "ply " << ply;
            bottomIndex = (bottomIndex + 1) % kBottomCycle.size();
        } else {
            ASSERT_TRUE(game.playMove(cycleMove(kTopCycle, topIndex))) << "ply " << ply;
            topIndex = (topIndex + 1) % kTopCycle.size();
        }
        if (ply < 79) {
            EXPECT_EQ(game.status(), GameStatus::Ongoing) << "ply " << ply;
        }
    }

    EXPECT_EQ(game.status(), GameStatus::Draw);
}

TEST(GameTest, PromotionResetsNoProgressCounter) {
    Board board;
    board.setPiece({ 6, 1 }, man(Side::Black));
    board.setPiece(kTopCycle.front(), king(Side::Red));
    Game game(board, Side::Black);

    const Move promotion = ordinary(6, 1, 7, 2, true);
    ASSERT_TRUE(game.isLegalMove(promotion));
    ASSERT_TRUE(game.playMove(promotion));
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    ASSERT_TRUE(game.board().pieceAt({ 7, 2 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 7, 2 }), king(Side::Black));

    std::size_t topIndex = 0;
    std::size_t bottomIndex = 0;
    for (int ply = 0; ply < 80; ++ply) {
        if (ply % 2 == 0) {
            ASSERT_TRUE(game.playMove(cycleMove(kTopCycle, topIndex))) << "ply " << ply;
            topIndex = (topIndex + 1) % kTopCycle.size();
        } else {
            ASSERT_TRUE(game.playMove(cycleMove(kBottomCycle, bottomIndex))) << "ply " << ply;
            bottomIndex = (bottomIndex + 1) % kBottomCycle.size();
        }
        if (ply < 79) {
            EXPECT_EQ(game.status(), GameStatus::Ongoing) << "ply " << ply;
        }
    }

    EXPECT_EQ(game.status(), GameStatus::Draw);
}

TEST(GameTest, UndoRedoOrdinaryTurnsAndMoveHistory) {
    Game game;
    const Board initial = game.board();
    EXPECT_FALSE(game.canUndo());
    EXPECT_FALSE(game.canRedo());
    EXPECT_TRUE(game.moveHistory().empty());
    EXPECT_FALSE(game.undo());
    EXPECT_FALSE(game.redo());
    EXPECT_EQ(game.board(), initial);

    const Move blackMove = ordinary(2, 1, 3, 0);
    const Move redMove = ordinary(5, 0, 4, 1);
    ASSERT_TRUE(game.playMove(blackMove));
    ASSERT_TRUE(game.playMove(redMove));

    const Board afterBlack = applyMove(initial, blackMove);
    const Board afterRed = applyMove(afterBlack, redMove);
    EXPECT_EQ(game.board(), afterRed);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_TRUE(game.canUndo());
    EXPECT_FALSE(game.canRedo());

    std::vector<HistoryEntry> history = game.moveHistory();
    ASSERT_EQ(history.size(), 2u);
    EXPECT_EQ(history[0].side, Side::Black);
    EXPECT_EQ(history[0].move, blackMove);
    EXPECT_EQ(history[1].side, Side::Red);
    EXPECT_EQ(history[1].move, redMove);

    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.board(), afterBlack);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_TRUE(game.canUndo());
    EXPECT_TRUE(game.canRedo());
    history = game.moveHistory();
    ASSERT_EQ(history.size(), 1u);
    EXPECT_EQ(history[0].side, Side::Black);
    EXPECT_EQ(history[0].move, blackMove);

    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.board(), initial);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_TRUE(game.canRedo());
    EXPECT_FALSE(game.canUndo());
    EXPECT_TRUE(game.moveHistory().empty());
    EXPECT_FALSE(game.undo());

    ASSERT_TRUE(game.redo());
    EXPECT_EQ(game.board(), afterBlack);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.moveHistory().size(), 1u);

    ASSERT_TRUE(game.redo());
    EXPECT_EQ(game.board(), afterRed);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.moveHistory().size(), 2u);
    EXPECT_FALSE(game.redo());

    ASSERT_TRUE(game.undo());
    const Move redAlternative = ordinary(5, 2, 4, 3);
    ASSERT_TRUE(game.isLegalMove(redAlternative));
    ASSERT_TRUE(game.playMove(redAlternative));

    EXPECT_FALSE(game.canRedo());
    EXPECT_FALSE(game.redo());
    history = game.moveHistory();
    ASSERT_EQ(history.size(), 2u);
    EXPECT_EQ(history[1].side, Side::Red);
    EXPECT_EQ(history[1].move, redAlternative);
    EXPECT_EQ(game.board(), applyMove(afterBlack, redAlternative));
}

TEST(GameTest, UndoRedoMultiJumpAsSingleTurn) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Black));
    board.setPiece({ 2, 3 }, man(Side::Red));
    board.setPiece({ 4, 3 }, man(Side::Red));
    board.setPiece({ 6, 7 }, man(Side::Red));
    Game game(board, Side::Black);

    const Move complete =
        makeMove({ at(1, 2), at(3, 4), at(5, 2) }, { man(Side::Red), man(Side::Red) });
    ASSERT_TRUE(game.playMove(complete));
    const Board after = game.board();
    EXPECT_EQ(after.countPieces(Side::Red), 1);
    EXPECT_EQ(after.countPieces(Side::Black), 1);

    std::vector<HistoryEntry> history = game.moveHistory();
    ASSERT_EQ(history.size(), 1u);
    EXPECT_EQ(history[0].side, Side::Black);
    EXPECT_EQ(history[0].move, complete);

    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.board(), board);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_TRUE(game.moveHistory().empty());
    EXPECT_FALSE(game.canUndo());
    EXPECT_TRUE(game.canRedo());

    ASSERT_TRUE(game.redo());
    EXPECT_EQ(game.board(), after);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    history = game.moveHistory();
    ASSERT_EQ(history.size(), 1u);
    EXPECT_EQ(history[0].move, complete);
    EXPECT_FALSE(game.canRedo());
}

TEST(GameTest, UndoRedoRestoresPromotion) {
    Board board;
    board.setPiece({ 6, 1 }, man(Side::Black));
    board.setPiece({ 0, 7 }, king(Side::Red));
    Game game(board, Side::Black);

    const Move promotion = ordinary(6, 1, 7, 2, true);
    ASSERT_TRUE(game.playMove(promotion));
    ASSERT_TRUE(game.board().pieceAt({ 7, 2 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 7, 2 }), king(Side::Black));
    EXPECT_EQ(game.moveHistory().size(), 1u);
    EXPECT_TRUE(game.moveHistory()[0].move.promoted);

    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.board(), board);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_TRUE(game.moveHistory().empty());
    ASSERT_TRUE(game.board().pieceAt({ 6, 1 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 6, 1 }), man(Side::Black));
    EXPECT_FALSE(game.board().pieceAt({ 7, 2 }).has_value());

    ASSERT_TRUE(game.redo());
    ASSERT_TRUE(game.board().pieceAt({ 7, 2 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 7, 2 }), king(Side::Black));
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.moveHistory().size(), 1u);
}

TEST(GameTest, UndoRedoRestoresTerminalWin) {
    Board board;
    board.setPiece({ 5, 2 }, man(Side::Black));
    board.setPiece({ 6, 3 }, man(Side::Red));
    Game game(board, Side::Black);

    const Move capture = makeMove({ at(5, 2), at(7, 4) }, { man(Side::Red) }, true);
    ASSERT_TRUE(game.playMove(capture));
    const Board wonBoard = game.board();
    EXPECT_EQ(game.status(), GameStatus::BlackWins);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_TRUE(game.legalMoves().empty());

    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.board(), board);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_FALSE(game.legalMoves().empty());
    EXPECT_TRUE(game.moveHistory().empty());
    ASSERT_TRUE(game.board().pieceAt({ 6, 3 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 6, 3 }), man(Side::Red));

    ASSERT_TRUE(game.redo());
    EXPECT_EQ(game.board(), wonBoard);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.status(), GameStatus::BlackWins);
    EXPECT_TRUE(game.legalMoves().empty());
    std::vector<HistoryEntry> history = game.moveHistory();
    ASSERT_EQ(history.size(), 1u);
    EXPECT_EQ(history[0].side, Side::Black);
    EXPECT_EQ(history[0].move, capture);
}

TEST(GameTest, UndoRedoRestoresRepetitionHistory) {
    Board board;
    board.setPiece({ 0, 1 }, king(Side::Black));
    board.setPiece({ 7, 6 }, king(Side::Red));
    Game game(board, Side::Black);

    const std::vector<Move> cycle = {
        makeMove({ at(0, 1), at(1, 0) }),
        makeMove({ at(7, 6), at(6, 7) }),
        makeMove({ at(1, 0), at(0, 1) }),
        makeMove({ at(6, 7), at(7, 6) }),
    };
    for (int ply = 0; ply < 8; ++ply) {
        ASSERT_TRUE(game.playMove(cycle[static_cast<std::size_t>(ply % 4)])) << "ply " << ply;
    }
    ASSERT_EQ(game.status(), GameStatus::Draw);
    EXPECT_EQ(game.moveHistory().size(), 8u);

    for (int ply = 0; ply < 8; ++ply) {
        ASSERT_TRUE(game.undo());
    }
    EXPECT_EQ(game.board(), board);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_TRUE(game.moveHistory().empty());
    EXPECT_FALSE(game.canUndo());
    EXPECT_TRUE(game.canRedo());

    for (int ply = 0; ply < 8; ++ply) {
        ASSERT_TRUE(game.redo());
        if (ply < 7) {
            EXPECT_EQ(game.status(), GameStatus::Ongoing) << "ply " << ply + 1;
        }
    }
    EXPECT_EQ(game.status(), GameStatus::Draw);
    EXPECT_EQ(game.board(), board);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.moveHistory().size(), 8u);
    EXPECT_FALSE(game.canRedo());
}

TEST(GameTest, PositionReturnsIndependentSnapshot) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 4, 5 }, king(Side::Red));
    Game game(board, Side::Black);

    const PositionKey snapshot = game.position();
    EXPECT_EQ(snapshot.board, board);
    EXPECT_EQ(snapshot.sideToMove, Side::Black);

    const Move move = makeMove({ at(3, 2), at(2, 1) });
    ASSERT_TRUE(game.playMove(move));
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_NE(game.position(), snapshot);
    EXPECT_EQ(snapshot.board, board);
    EXPECT_EQ(snapshot.sideToMove, Side::Black);

    EXPECT_EQ(generateLegalMoves(snapshot.board, snapshot.sideToMove),
              generateLegalMoves(board, Side::Black));
}

TEST(GameTest, NewMoveAfterUndoFromTerminalDrawClearsRedo) {
    Board board;
    board.setPiece({ 0, 1 }, king(Side::Black));
    board.setPiece({ 7, 6 }, king(Side::Red));
    Game game(board, Side::Black);

    const std::vector<Move> cycle = {
        makeMove({ at(0, 1), at(1, 0) }),
        makeMove({ at(7, 6), at(6, 7) }),
        makeMove({ at(1, 0), at(0, 1) }),
        makeMove({ at(6, 7), at(7, 6) }),
    };
    for (int ply = 0; ply < 8; ++ply) {
        ASSERT_TRUE(game.playMove(cycle[static_cast<std::size_t>(ply % 4)])) << "ply " << ply;
    }
    ASSERT_EQ(game.status(), GameStatus::Draw);

    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_TRUE(game.canRedo());

    const Move newMove = makeMove({ at(6, 7), at(5, 6) });
    ASSERT_TRUE(game.isLegalMove(newMove));
    ASSERT_TRUE(game.playMove(newMove));

    EXPECT_FALSE(game.canRedo());
    EXPECT_FALSE(game.redo());
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    ASSERT_TRUE(game.board().pieceAt({ 5, 6 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 5, 6 }), king(Side::Red));

    const std::vector<HistoryEntry> history = game.moveHistory();
    ASSERT_EQ(history.size(), 8u);
    EXPECT_EQ(history.back().side, Side::Red);
    EXPECT_EQ(history.back().move, newMove);
}

TEST(GameTest, UndoRedoRestoresNoProgressCounterAfterPromotionReset) {
    Board board;
    board.setPiece(kBottomCycle.front(), king(Side::Black));
    board.setPiece(kTopCycle.front(), king(Side::Red));
    board.setPiece({ 6, 7 }, man(Side::Black));
    Game game(board, Side::Red);

    std::size_t topIndex = 0;
    std::size_t bottomIndex = 0;
    for (int ply = 0; ply < 79; ++ply) {
        if (ply % 2 == 0) {
            ASSERT_TRUE(game.playMove(cycleMove(kTopCycle, topIndex))) << "ply " << ply;
            topIndex = (topIndex + 1) % kTopCycle.size();
        } else {
            ASSERT_TRUE(game.playMove(cycleMove(kBottomCycle, bottomIndex))) << "ply " << ply;
            bottomIndex = (bottomIndex + 1) % kBottomCycle.size();
        }
        EXPECT_EQ(game.status(), GameStatus::Ongoing) << "ply " << ply;
    }
    ASSERT_EQ(game.sideToMove(), Side::Black);
    ASSERT_EQ(game.moveHistory().size(), 79u);

    const Move promotion = ordinary(6, 7, 7, 6, true);
    ASSERT_TRUE(game.isLegalMove(promotion));
    ASSERT_TRUE(game.playMove(promotion));
    const Board afterPromotion = game.board();
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    ASSERT_TRUE(game.board().pieceAt({ 7, 6 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 7, 6 }), king(Side::Black));

    ASSERT_TRUE(game.undo());
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.sideToMove(), Side::Black);
    EXPECT_EQ(game.moveHistory().size(), 79u);
    EXPECT_TRUE(game.canRedo());
    EXPECT_FALSE(game.board().pieceAt({ 7, 6 }).has_value());
    ASSERT_TRUE(game.board().pieceAt({ 6, 7 }).has_value());
    EXPECT_EQ(*game.board().pieceAt({ 6, 7 }), man(Side::Black));

    ASSERT_TRUE(game.redo());
    EXPECT_EQ(game.board(), afterPromotion);
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    EXPECT_EQ(game.sideToMove(), Side::Red);
    EXPECT_EQ(game.moveHistory().size(), 80u);

    ASSERT_TRUE(game.undo());
    ASSERT_EQ(game.sideToMove(), Side::Black);
    const Move nonProgressMove = cycleMove(kBottomCycle, bottomIndex);
    ASSERT_TRUE(game.isLegalMove(nonProgressMove));
    ASSERT_TRUE(game.playMove(nonProgressMove));
    EXPECT_EQ(game.status(), GameStatus::Draw);
    EXPECT_FALSE(game.canRedo());
    EXPECT_EQ(game.moveHistory().size(), 80u);
}

}  // namespace
}  // namespace checkers
