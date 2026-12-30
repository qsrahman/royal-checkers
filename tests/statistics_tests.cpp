#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "storage/file_io.h"
#include "storage/statistics.h"
#include "ui/game_setup.h"

namespace checkers {
namespace {

using Json = nlohmann::ordered_json;

Square at(int row, int col) {
    return Square{ row, col };
}

const std::optional<ComputerOpponent> kNoComputer;

TEST(StatisticsTest, StartsAtZero) {
    const Statistics statistics;
    EXPECT_EQ(statistics.totalGames(), 0);
    EXPECT_EQ(statistics.totalDraws(), 0);
    EXPECT_EQ(statistics.totalVsComputer().games(), 0);
    EXPECT_EQ(statistics.local.games(), 0);
}

TEST(StatisticsTest, ARecordedLocalGameCountsByColorAndDraws) {
    Statistics statistics;
    recordResult(statistics, kNoComputer, GameStatus::BlackWins);
    recordResult(statistics, kNoComputer, GameStatus::BlackWins);
    recordResult(statistics, kNoComputer, GameStatus::RedWins);
    recordResult(statistics, kNoComputer, GameStatus::Draw);

    EXPECT_EQ(statistics.local.blackWins, 2);
    EXPECT_EQ(statistics.local.redWins, 1);
    EXPECT_EQ(statistics.local.draws, 1);
    EXPECT_EQ(statistics.local.games(), 4);
    EXPECT_EQ(statistics.totalVsComputer().games(), 0);
}

TEST(StatisticsTest, AGameAgainstTheComputerIsRecordedFromTheHumansView) {
    for (const Difficulty difficulty : { Difficulty::Easy, Difficulty::Medium, Difficulty::Hard }) {
        for (const Side computerSide : { Side::Black, Side::Red }) {
            const Side human = computerSide == Side::Black ? Side::Red : Side::Black;
            const GameStatus humanWins =
                human == Side::Black ? GameStatus::BlackWins : GameStatus::RedWins;
            const GameStatus computerWins =
                human == Side::Black ? GameStatus::RedWins : GameStatus::BlackWins;
            const ComputerOpponent opponent{ computerSide, difficulty };

            Statistics statistics;
            recordResult(statistics, opponent, humanWins);
            recordResult(statistics, opponent, humanWins);
            recordResult(statistics, opponent, computerWins);
            recordResult(statistics, opponent, GameStatus::Draw);

            const ComputerRecord& record = statistics.vsComputer(difficulty);
            EXPECT_EQ(record.wins, 2);
            EXPECT_EQ(record.losses, 1);
            EXPECT_EQ(record.draws, 1);
            // Nothing leaks into the other levels or the local record.
            EXPECT_EQ(statistics.totalVsComputer().games(), 4);
            EXPECT_EQ(statistics.local.games(), 0);
        }
    }
}

TEST(StatisticsTest, DifficultiesAreKeptApart) {
    Statistics statistics;
    recordResult(statistics, ComputerOpponent{ Side::Red, Difficulty::Easy },
                 GameStatus::BlackWins);
    recordResult(statistics, ComputerOpponent{ Side::Red, Difficulty::Medium },
                 GameStatus::RedWins);
    recordResult(statistics, ComputerOpponent{ Side::Red, Difficulty::Hard }, GameStatus::Draw);

    EXPECT_EQ(statistics.vsComputer(Difficulty::Easy).wins, 1);
    EXPECT_EQ(statistics.vsComputer(Difficulty::Medium).losses, 1);
    EXPECT_EQ(statistics.vsComputer(Difficulty::Hard).draws, 1);
    EXPECT_EQ(statistics.vsComputer(Difficulty::Easy).games(), 1);
    EXPECT_EQ(statistics.vsComputer(Difficulty::Medium).games(), 1);
    EXPECT_EQ(statistics.vsComputer(Difficulty::Hard).games(), 1);
}

TEST(StatisticsTest, AnOngoingGameIsNeverRecorded) {
    Statistics statistics;
    recordResult(statistics, kNoComputer, GameStatus::Ongoing);
    recordResult(statistics, ComputerOpponent{}, GameStatus::Ongoing);
    EXPECT_EQ(statistics.totalGames(), 0);
}

TEST(StatisticsTest, OverallTotalsCombineBothKinds) {
    Statistics statistics;
    recordResult(statistics, kNoComputer, GameStatus::BlackWins);
    recordResult(statistics, kNoComputer, GameStatus::Draw);
    recordResult(statistics, ComputerOpponent{ Side::Red, Difficulty::Hard }, GameStatus::Draw);
    recordResult(statistics, ComputerOpponent{ Side::Red, Difficulty::Easy },
                 GameStatus::BlackWins);
    recordResult(statistics, ComputerOpponent{ Side::Red, Difficulty::Easy }, GameStatus::RedWins);

    EXPECT_EQ(statistics.totalGames(), 5);
    EXPECT_EQ(statistics.totalDraws(), 2);
    const ComputerRecord vs = statistics.totalVsComputer();
    EXPECT_EQ(vs.wins, 1);
    EXPECT_EQ(vs.losses, 1);
    EXPECT_EQ(vs.draws, 1);
}

// ---- Counting a game once ----

Game finishedGame() {
    Board board;
    board.setPiece(at(2, 1), Piece{ Side::Black, PieceType::Man });
    board.setPiece(at(3, 2), Piece{ Side::Red, PieceType::Man });
    Game game(board, Side::Black);
    EXPECT_TRUE(game.playMove(game.legalMoves().front()));
    EXPECT_EQ(game.status(), GameStatus::BlackWins);
    return game;
}

TEST(ResultRecorderTest, CountsAFinishedGameExactlyOnce) {
    ResultRecorder recorder;
    recorder.startGame(false);
    Game game;
    EXPECT_FALSE(recorder.shouldRecord(game));  // ongoing

    const Game finished = finishedGame();
    EXPECT_TRUE(recorder.shouldRecord(finished));
    EXPECT_FALSE(recorder.shouldRecord(finished));  // reopening the result, redrawing, and so on
    EXPECT_FALSE(recorder.shouldRecord(finished));
}

TEST(ResultRecorderTest, UndoingOutOfAFinishedGameAndFinishingAgainDoesNotCountTwice) {
    ResultRecorder recorder;
    recorder.startGame(false);
    Game game = finishedGame();
    EXPECT_TRUE(recorder.shouldRecord(game));

    ASSERT_TRUE(game.undo());
    EXPECT_FALSE(recorder.shouldRecord(game));
    ASSERT_TRUE(game.redo());
    EXPECT_FALSE(recorder.shouldRecord(game));
}

TEST(ResultRecorderTest, ANewGameOrRestartCountsAgain) {
    ResultRecorder recorder;
    recorder.startGame(false);
    const Game finished = finishedGame();
    EXPECT_TRUE(recorder.shouldRecord(finished));

    recorder.startGame(false);
    EXPECT_TRUE(recorder.shouldRecord(finished));
}

TEST(ResultRecorderTest, RestartingAnUnfinishedGameCountsNothing) {
    ResultRecorder recorder;
    recorder.startGame(false);
    Game game;
    ASSERT_TRUE(game.playMove(game.legalMoves().front()));
    EXPECT_FALSE(recorder.shouldRecord(game));
    recorder.startGame(false);  // restart
    EXPECT_FALSE(recorder.shouldRecord(Game()));
}

TEST(ResultRecorderTest, ALoadedFinishedGameWasAlreadyCounted) {
    ResultRecorder recorder;
    const Game finished = finishedGame();
    recorder.startGame(true);
    EXPECT_FALSE(recorder.shouldRecord(finished));
}

// ---- Persistence ----

Json validJson() {
    Statistics statistics;
    recordResult(statistics, kNoComputer, GameStatus::RedWins);
    return Json::parse(serializeStatistics(statistics));
}

void expectRefused(const Json& json) {
    const StatisticsResult result = parseStatistics(json.dump());
    EXPECT_FALSE(result.error.empty()) << json.dump();
    EXPECT_EQ(result.statistics.totalGames(), 0);
}

TEST(StatisticsFormatTest, RoundTripsEveryCounter) {
    Statistics statistics;
    int next = 1;
    for (ComputerRecord& record : statistics.computer) {
        record.wins = next++;
        record.losses = next++;
        record.draws = next++;
    }
    statistics.local.blackWins = next++;
    statistics.local.redWins = next++;
    statistics.local.draws = next++;

    const StatisticsResult result = parseStatistics(serializeStatistics(statistics));
    ASSERT_TRUE(result.error.empty()) << result.error;
    for (const Difficulty difficulty : { Difficulty::Easy, Difficulty::Medium, Difficulty::Hard }) {
        EXPECT_EQ(result.statistics.vsComputer(difficulty).wins,
                  statistics.vsComputer(difficulty).wins);
        EXPECT_EQ(result.statistics.vsComputer(difficulty).losses,
                  statistics.vsComputer(difficulty).losses);
        EXPECT_EQ(result.statistics.vsComputer(difficulty).draws,
                  statistics.vsComputer(difficulty).draws);
    }
    EXPECT_EQ(result.statistics.local.blackWins, statistics.local.blackWins);
    EXPECT_EQ(result.statistics.local.redWins, statistics.local.redWins);
    EXPECT_EQ(result.statistics.local.draws, statistics.local.draws);
}

TEST(StatisticsFormatTest, TheFileIsReadableJsonWithAVersion) {
    const Json json = validJson();
    EXPECT_EQ(json.at("version"), kStatisticsVersion);
    EXPECT_EQ(json.at("local").at("redWins"), 1);
    EXPECT_EQ(json.at("vsComputer").at("hard").at("wins"), 0);
}

TEST(StatisticsFormatTest, UnknownExtraFieldsAreIgnored) {
    Json json = validJson();
    json["streak"] = 4;
    json["local"]["abandoned"] = 9;
    EXPECT_TRUE(parseStatistics(json.dump()).error.empty());
}

TEST(StatisticsFormatTest, RefusesTextThatIsNotStatistics) {
    for (const std::string text : { "", "not json", "{", "[]", "null", "3", "{}" }) {
        EXPECT_FALSE(parseStatistics(text).error.empty()) << text;
    }
}

TEST(StatisticsFormatTest, RefusesAnyOtherVersion) {
    for (const Json& version : { Json(0), Json(2), Json("1"), Json(1.5), Json(nullptr) }) {
        Json json = validJson();
        json["version"] = version;
        expectRefused(json);
    }
}

TEST(StatisticsFormatTest, RefusesMissingSectionsAndCounters) {
    Json json = validJson();
    json.erase("vsComputer");
    expectRefused(json);

    json = validJson();
    json.erase("local");
    expectRefused(json);

    json = validJson();
    json["vsComputer"].erase("medium");
    expectRefused(json);

    for (const char* key : { "wins", "losses", "draws" }) {
        json = validJson();
        json["vsComputer"]["hard"].erase(key);
        expectRefused(json);
    }
    for (const char* key : { "blackWins", "redWins", "draws" }) {
        json = validJson();
        json["local"].erase(key);
        expectRefused(json);
    }
}

TEST(StatisticsFormatTest, RefusesBadCounters) {
    for (const Json& value : { Json(-1), Json(kMaxStatisticCount + 1), Json(1.5), Json("3"),
                               Json(true), Json(nullptr), Json::array() }) {
        Json json = validJson();
        json["vsComputer"]["easy"]["wins"] = value;
        expectRefused(json);

        json = validJson();
        json["local"]["draws"] = value;
        expectRefused(json);
    }
    Json json = validJson();
    json["vsComputer"] = 5;
    expectRefused(json);
    json = validJson();
    json["local"] = "none";
    expectRefused(json);
}

TEST(StatisticsFormatTest, AMaximumSizedFileStillSumsWithoutOverflow) {
    Statistics statistics;
    for (ComputerRecord& record : statistics.computer) {
        record.wins = record.losses = record.draws = kMaxStatisticCount;
    }
    statistics.local.blackWins = statistics.local.redWins = statistics.local.draws =
        kMaxStatisticCount;
    const StatisticsResult result = parseStatistics(serializeStatistics(statistics));
    ASSERT_TRUE(result.error.empty());
    EXPECT_EQ(result.statistics.totalGames(), 12 * kMaxStatisticCount);
}

class StatisticsFileTest : public ::testing::Test {
protected:
    void SetUp() override {
        directory_ = std::filesystem::temp_directory_path() /
                     ("royal-checkers-stats-" + std::to_string(std::rand()) + "-" +
                      ::testing::UnitTest::GetInstance()->current_test_info()->name());
        std::filesystem::remove_all(directory_);
        std::filesystem::create_directories(directory_);
    }
    void TearDown() override { std::filesystem::remove_all(directory_); }

    std::string contents(const std::filesystem::path& path) {
        std::ifstream in(path);
        return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    }

    std::filesystem::path directory_;
};

TEST_F(StatisticsFileTest, SavesAndLoadsAndASecondSaveReplacesTheFirst) {
    const std::filesystem::path path = directory_ / "nested" / "statistics.json";
    Statistics statistics;
    recordResult(statistics, ComputerOpponent{ Side::Red, Difficulty::Hard },
                 GameStatus::BlackWins);
    EXPECT_FALSE(saveStatisticsToFile(path, statistics).has_value());
    recordResult(statistics, kNoComputer, GameStatus::Draw);
    EXPECT_FALSE(saveStatisticsToFile(path, statistics).has_value());
    EXPECT_FALSE(std::filesystem::exists(path.string() + ".tmp"));

    const StatisticsResult loaded = loadStatisticsFromFile(path);
    ASSERT_TRUE(loaded.error.empty()) << loaded.error;
    EXPECT_EQ(loaded.statistics.vsComputer(Difficulty::Hard).wins, 1);
    EXPECT_EQ(loaded.statistics.local.draws, 1);
    EXPECT_EQ(loaded.statistics.totalGames(), 2);
}

TEST_F(StatisticsFileTest, AMissingFileIsZerosWithoutAnError) {
    const StatisticsResult result = loadStatisticsFromFile(directory_ / "none.json");
    EXPECT_TRUE(result.error.empty());
    EXPECT_EQ(result.statistics.totalGames(), 0);
}

TEST_F(StatisticsFileTest, ADamagedFileIsReportedAndLeftUntouched) {
    const std::filesystem::path path = directory_ / "statistics.json";
    std::ofstream(path) << "{ \"version\": 1, \"local\": ";
    const StatisticsResult result = loadStatisticsFromFile(path);
    EXPECT_FALSE(result.error.empty());
    EXPECT_EQ(result.statistics.totalGames(), 0);
    EXPECT_EQ(contents(path), "{ \"version\": 1, \"local\": ");
}

TEST_F(StatisticsFileTest, AnOversizedFileIsRefused) {
    const std::filesystem::path path = directory_ / "statistics.json";
    std::ofstream(path) << std::string(200 * 1024, ' ');
    EXPECT_FALSE(loadStatisticsFromFile(path).error.empty());
}

TEST_F(StatisticsFileTest, SettingAsideKeepsTheDamagedFileAndFreesThePath) {
    const std::filesystem::path path = directory_ / "statistics.json";
    std::ofstream(path) << "first damage";
    const auto aside = setAsideDamagedFile(path);
    ASSERT_TRUE(aside.has_value());
    EXPECT_FALSE(std::filesystem::exists(path));
    EXPECT_EQ(contents(*aside), "first damage");

    // A later damaged file replaces the earlier set-aside copy rather than failing.
    std::ofstream(path) << "second damage";
    ASSERT_TRUE(setAsideDamagedFile(path).has_value());
    EXPECT_EQ(contents(*aside), "second damage");

    // Nothing to set aside is reported, not thrown.
    EXPECT_FALSE(setAsideDamagedFile(path).has_value());
}

TEST(StatisticsFormatTest, TheDefaultPathIsInApplicationSupport) {
    const char* original = std::getenv("HOME");
    const std::string saved = original != nullptr ? original : "";
    setenv("HOME", "/Users/example", 1);
    EXPECT_EQ(defaultStatisticsPath(),
              std::filesystem::path("/Users/example/Library/Application Support/Royal Checkers/"
                                    "statistics.json"));
    if (original != nullptr) {
        setenv("HOME", saved.c_str(), 1);
    } else {
        unsetenv("HOME");
    }
}

}  // namespace
}  // namespace checkers
