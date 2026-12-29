#include <gtest/gtest.h>

#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "ui/sound.h"

namespace checkers {
namespace {

Move quietMove() {
    Move move;
    move.from = Square{ 5, 0 };
    move.landings = { Square{ 4, 1 } };
    return move;
}

Move captureMove() {
    Move move;
    move.from = Square{ 5, 0 };
    move.landings = { Square{ 3, 2 } };
    move.captured = { Piece{ Side::Red, PieceType::Man } };
    return move;
}

TEST(SoundCueTest, ChoosesTheMostSignificantEventOfATurn) {
    EXPECT_EQ(cueFor(quietMove(), GameStatus::Ongoing), SoundCue::Move);
    EXPECT_EQ(cueFor(captureMove(), GameStatus::Ongoing), SoundCue::Capture);

    Move crowning = quietMove();
    crowning.promoted = true;
    EXPECT_EQ(cueFor(crowning, GameStatus::Ongoing), SoundCue::Promotion);

    Move crowningCapture = captureMove();
    crowningCapture.promoted = true;
    EXPECT_EQ(cueFor(crowningCapture, GameStatus::Ongoing), SoundCue::Promotion);

    for (const GameStatus status :
         { GameStatus::BlackWins, GameStatus::RedWins, GameStatus::Draw }) {
        EXPECT_EQ(cueFor(quietMove(), status), SoundCue::GameEnd);
        EXPECT_EQ(cueFor(crowningCapture, status), SoundCue::GameEnd);
    }
}

TEST(SoundCueTest, EveryCueHasItsOwnFile) {
    const std::vector<std::string> names = { soundFileName(SoundCue::Move),
                                             soundFileName(SoundCue::Capture),
                                             soundFileName(SoundCue::Promotion),
                                             soundFileName(SoundCue::GameEnd) };
    for (std::size_t i = 0; i < names.size(); ++i) {
        EXPECT_NE(names[i].find(".wav"), std::string::npos);
        for (std::size_t j = i + 1; j < names.size(); ++j) {
            EXPECT_NE(names[i], names[j]);
        }
    }
}

TEST(SoundGainTest, FollowsASquaredCurveFromSilenceToFull) {
    EXPECT_DOUBLE_EQ(soundGain(0), 0.0);
    EXPECT_DOUBLE_EQ(soundGain(50), 0.25);
    EXPECT_DOUBLE_EQ(soundGain(100), 1.0);
    for (int volume = 1; volume <= 100; ++volume) {
        EXPECT_GT(soundGain(volume), soundGain(volume - 1)) << volume;
    }
}

TEST(SoundGainTest, ClampsOutOfRangeVolumes) {
    EXPECT_DOUBLE_EQ(soundGain(-10), 0.0);
    EXPECT_DOUBLE_EQ(soundGain(1000), 1.0);
}

TEST(SoundAssetsTest, EveryShippedSoundIsAShortWavFile) {
    for (const SoundCue cue :
         { SoundCue::Move, SoundCue::Capture, SoundCue::Promotion, SoundCue::GameEnd }) {
        const std::string path =
            std::string(ROYAL_CHECKERS_ASSET_DIR) + "/sounds/" + soundFileName(cue);
        std::ifstream in(path, std::ios::binary);
        ASSERT_TRUE(in.good()) << path;
        const std::string bytes((std::istreambuf_iterator<char>(in)),
                                std::istreambuf_iterator<char>());
        ASSERT_GT(bytes.size(), 44u) << path;
        EXPECT_EQ(bytes.substr(0, 4), "RIFF") << path;
        EXPECT_EQ(bytes.substr(8, 4), "WAVE") << path;
        EXPECT_LT(bytes.size(), 200u * 1024u) << path;
    }
}

}  // namespace
}  // namespace checkers
