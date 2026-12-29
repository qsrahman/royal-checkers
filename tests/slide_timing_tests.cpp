#include <gtest/gtest.h>

#include "ui/slide_timing.h"

namespace checkers {
namespace {

TEST(SlideTimingTest, ProgressesThroughEachSegment) {
    SlideProgress start = slideProgress(0.0, 3, 100.0);
    EXPECT_EQ(start.segment, 0);
    EXPECT_DOUBLE_EQ(start.fraction, 0.0);
    EXPECT_FALSE(start.finished);

    const SlideProgress second = slideProgress(150.0, 3, 100.0);
    EXPECT_EQ(second.segment, 1);
    EXPECT_DOUBLE_EQ(second.fraction, 0.5);
    EXPECT_FALSE(second.finished);

    const SlideProgress last = slideProgress(299.0, 3, 100.0);
    EXPECT_EQ(last.segment, 2);
    EXPECT_FALSE(last.finished);
}

TEST(SlideTimingTest, FinishesAtTheEndAndStaysOnTheLastSegment) {
    const SlideProgress done = slideProgress(300.0, 3, 100.0);
    EXPECT_TRUE(done.finished);
    EXPECT_EQ(done.segment, 2);
    EXPECT_DOUBLE_EQ(done.fraction, 1.0);
    EXPECT_TRUE(slideProgress(10000.0, 3, 100.0).finished);
    EXPECT_TRUE(slideProgress(0.0, 0, 100.0).finished);
}

TEST(SlideTimingTest, EasingIsMonotonicWithFixedEnds) {
    EXPECT_DOUBLE_EQ(easeInOut(0.0), 0.0);
    EXPECT_DOUBLE_EQ(easeInOut(1.0), 1.0);
    EXPECT_DOUBLE_EQ(easeInOut(0.5), 0.5);
    EXPECT_LT(easeInOut(0.25), 0.25);
    EXPECT_GT(easeInOut(0.75), 0.75);
}

}  // namespace
}  // namespace checkers
