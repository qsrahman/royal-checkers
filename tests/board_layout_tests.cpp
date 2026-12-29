#include <gtest/gtest.h>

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

}  // namespace
}  // namespace checkers
