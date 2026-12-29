#include <gtest/gtest.h>

#include <set>
#include <utility>
#include <vector>

#include "ui/board_layout.h"

namespace checkers {
namespace {

TEST(BoardLayoutTest, SquareFillsViewAtNativeSize) {
    const BoardLayout layout(560, 560);
    EXPECT_DOUBLE_EQ(layout.scale(), 1.0);
    EXPECT_DOUBLE_EQ(layout.originX(), 0.0);
    EXPECT_DOUBLE_EQ(layout.originY(), 0.0);
}

TEST(BoardLayoutTest, CentersTheSquareViewInAWideWindow) {
    const BoardLayout layout(1120, 560);
    EXPECT_DOUBLE_EQ(layout.scale(), 1.0);
    EXPECT_DOUBLE_EQ(layout.originX(), 280.0);
    EXPECT_DOUBLE_EQ(layout.originY(), 0.0);
}

TEST(BoardLayoutTest, ScalesByTheShorterSide) {
    const BoardLayout tall(560, 1120);
    EXPECT_DOUBLE_EQ(tall.scale(), 1.0);
    EXPECT_DOUBLE_EQ(tall.originY(), 280.0);

    const BoardLayout big(1120, 2000);
    EXPECT_DOUBLE_EQ(big.scale(), 2.0);
}

TEST(BoardLayoutTest, SquareOriginsFollowOrientation) {
    double x = 0.0;
    double y = 0.0;

    BoardLayout classic(560, 560);
    classic.squareOrigin({ 0, 0 }, x, y);
    EXPECT_DOUBLE_EQ(x, 24.0);
    EXPECT_DOUBLE_EQ(y, 24.0);
    classic.squareOrigin({ 7, 7 }, x, y);
    EXPECT_DOUBLE_EQ(x, 24.0 + 7 * 64.0);
    EXPECT_DOUBLE_EQ(y, 24.0 + 7 * 64.0);

    BoardLayout flipped(560, 560, true);
    flipped.squareOrigin({ 0, 0 }, x, y);
    EXPECT_DOUBLE_EQ(x, 24.0 + 7 * 64.0);
    EXPECT_DOUBLE_EQ(y, 24.0 + 7 * 64.0);
}

TEST(BoardLayoutTest, SquareAtIsTheInverseOfSquareOrigin) {
    for (const bool flipped : { false, true }) {
        for (const double size : { 400.0, 560.0, 913.0 }) {
            const BoardLayout layout(size + 100, size, flipped);
            for (int row = 0; row < kBoardSize; ++row) {
                for (int col = 0; col < kBoardSize; ++col) {
                    double x = 0.0;
                    double y = 0.0;
                    layout.squareOrigin({ row, col }, x, y);
                    // Probe the middle of the square in window pixels.
                    const double px = layout.originX() + (x + 32.0) * layout.scale();
                    const double py = layout.originY() + (y + 32.0) * layout.scale();
                    const auto square = layout.squareAt(px, py);
                    ASSERT_TRUE(square.has_value());
                    EXPECT_EQ(*square, (Square{ row, col }));
                }
            }
        }
    }
}

TEST(BoardLayoutTest, SquareAtRejectsFrameAndOutsidePixels) {
    const BoardLayout layout(560, 560);
    EXPECT_FALSE(layout.squareAt(10, 10).has_value());
    EXPECT_FALSE(layout.squareAt(23.9, 100).has_value());
    EXPECT_FALSE(layout.squareAt(24.0 + 512.0, 100).has_value());
    EXPECT_FALSE(layout.squareAt(-5, 100).has_value());
    EXPECT_TRUE(layout.squareAt(24.0, 24.0).has_value());
    EXPECT_TRUE(layout.squareAt(24.0 + 511.9, 24.0 + 511.9).has_value());
}

constexpr CursorDirection kAllDirections[] = { CursorDirection::Up, CursorDirection::Down,
                                               CursorDirection::Left, CursorDirection::Right };

std::vector<Square> playableSquares() {
    std::vector<Square> squares;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            if (isPlayableSquare(Square{ row, col })) {
                squares.push_back(Square{ row, col });
            }
        }
    }
    return squares;
}

TEST(MoveCursorTest, SidewaysMovesTwoColumnsAlongTheRow) {
    const KeyboardCursor start = makeCursor(Square{ 5, 2 }, false);
    EXPECT_EQ(moveCursor(start, CursorDirection::Left, false).square, (Square{ 5, 0 }));
    EXPECT_EQ(moveCursor(start, CursorDirection::Right, false).square, (Square{ 5, 4 }));
    // Mirrored board: screen-left is a higher column.
    const KeyboardCursor flipped = makeCursor(Square{ 2, 5 }, true);
    EXPECT_EQ(moveCursor(flipped, CursorDirection::Left, true).square, (Square{ 2, 7 }));
    EXPECT_EQ(moveCursor(flipped, CursorDirection::Right, true).square, (Square{ 2, 3 }));
}

TEST(MoveCursorTest, VerticalMovesOneRowToTheNearestPlayableSquare) {
    const KeyboardCursor start = makeCursor(Square{ 5, 2 }, false);
    // The square straight above is light, so the one to the right is taken.
    EXPECT_EQ(moveCursor(start, CursorDirection::Up, false).square, (Square{ 4, 3 }));
    EXPECT_EQ(moveCursor(start, CursorDirection::Down, false).square, (Square{ 6, 3 }));
    // At the right-hand edge the left neighbour is the only choice.
    const KeyboardCursor edge = makeCursor(Square{ 5, 6 }, false);
    EXPECT_EQ(moveCursor(edge, CursorDirection::Up, false).square, (Square{ 4, 7 }));
    const KeyboardCursor corner = makeCursor(Square{ 4, 7 }, false);
    EXPECT_EQ(moveCursor(corner, CursorDirection::Up, false).square, (Square{ 3, 6 }));
}

TEST(MoveCursorTest, GoingBackReturnsToTheSquareYouLeft) {
    for (const bool flipped : { false, true }) {
        for (const Square square : playableSquares()) {
            const KeyboardCursor start = makeCursor(square, flipped);
            for (const auto [there, back] :
                 { std::pair{ CursorDirection::Up, CursorDirection::Down },
                   std::pair{ CursorDirection::Down, CursorDirection::Up } }) {
                const KeyboardCursor moved = moveCursor(start, there, flipped);
                if (moved.square == start.square) {
                    continue;  // At the edge.
                }
                EXPECT_EQ(moveCursor(moved, back, flipped).square, start.square)
                    << square.row << "," << square.col << " flipped=" << flipped;
            }
        }
    }
}

TEST(MoveCursorTest, AlwaysStaysOnAPlayableSquare) {
    for (const bool flipped : { false, true }) {
        for (const Square square : playableSquares()) {
            for (const CursorDirection direction : kAllDirections) {
                const KeyboardCursor next =
                    moveCursor(makeCursor(square, flipped), direction, flipped);
                EXPECT_TRUE(isOnBoard(next.square));
                EXPECT_TRUE(isPlayableSquare(next.square));
            }
        }
    }
}

TEST(MoveCursorTest, StaysPutAtEveryEdge) {
    EXPECT_EQ(moveCursor(makeCursor(Square{ 0, 1 }, false), CursorDirection::Up, false).square,
              (Square{ 0, 1 }));
    EXPECT_EQ(moveCursor(makeCursor(Square{ 7, 0 }, false), CursorDirection::Down, false).square,
              (Square{ 7, 0 }));
    EXPECT_EQ(moveCursor(makeCursor(Square{ 5, 0 }, false), CursorDirection::Left, false).square,
              (Square{ 5, 0 }));
    EXPECT_EQ(moveCursor(makeCursor(Square{ 4, 7 }, false), CursorDirection::Right, false).square,
              (Square{ 4, 7 }));
    EXPECT_EQ(moveCursor(makeCursor(Square{ 7, 0 }, true), CursorDirection::Up, true).square,
              (Square{ 7, 0 }));
}

// Every playable square can be reached, from the starting square, whichever side is at the bottom.
TEST(MoveCursorTest, EverySquareIsReachableFromTheStart) {
    for (const bool flipped : { false, true }) {
        const Square start = flipped ? Square{ 2, 7 } : Square{ 5, 0 };
        std::set<std::pair<int, int>> seen{ { start.row, start.col } };
        std::vector<KeyboardCursor> frontier{ makeCursor(start, flipped) };
        while (!frontier.empty()) {
            const KeyboardCursor current = frontier.back();
            frontier.pop_back();
            for (const CursorDirection direction : kAllDirections) {
                const KeyboardCursor next = moveCursor(current, direction, flipped);
                if (seen.insert({ next.square.row, next.square.col }).second) {
                    frontier.push_back(next);
                }
            }
        }
        EXPECT_EQ(seen.size(), 32u) << "flipped=" << flipped;
    }
}

// What matters is what the player sees: an arrow key moves the cursor that way on screen,
// whichever side of the board is at the bottom.
TEST(MoveCursorTest, MovesTheWayTheArrowPointsOnScreen) {
    for (const bool flipped : { false, true }) {
        const BoardLayout layout(560, 560, flipped);
        const Square start{ 3, 4 };
        const KeyboardCursor cursor = makeCursor(start, flipped);
        double x = 0.0;
        double y = 0.0;
        layout.squareOrigin(start, x, y);

        double nx = 0.0;
        double ny = 0.0;
        layout.squareOrigin(moveCursor(cursor, CursorDirection::Up, flipped).square, nx, ny);
        EXPECT_LT(ny, y);
        layout.squareOrigin(moveCursor(cursor, CursorDirection::Down, flipped).square, nx, ny);
        EXPECT_GT(ny, y);
        layout.squareOrigin(moveCursor(cursor, CursorDirection::Left, flipped).square, nx, ny);
        EXPECT_LT(nx, x);
        EXPECT_EQ(ny, y);
        layout.squareOrigin(moveCursor(cursor, CursorDirection::Right, flipped).square, nx, ny);
        EXPECT_GT(nx, x);
        EXPECT_EQ(ny, y);
    }
}

}  // namespace
}  // namespace checkers
