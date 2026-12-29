#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "storage/persistence.h"

namespace checkers {
namespace {

using Json = nlohmann::ordered_json;

Square at(int row, int col) {
    return Square{ row, col };
}

Piece man(Side side) {
    return Piece{ side, PieceType::Man };
}

Piece king(Side side) {
    return Piece{ side, PieceType::King };
}

// Plays the legal turn that visits exactly these squares.
bool playPath(Game& game, const std::vector<Square>& path) {
    for (const Move& move : game.legalMoves()) {
        const std::vector<Square> landings(path.begin() + 1, path.end());
        if (move.from == path.front() && move.landings == landings) {
            return game.playMove(move);
        }
    }
    return false;
}

// Plays the first legal turn `count` times; with `varied` the choice cycles through the list.
void playTurns(Game& game, int count, bool varied = true) {
    for (int i = 0; i < count && game.status() == GameStatus::Ongoing; ++i) {
        const std::vector<Move>& legal = game.legalMoves();
        ASSERT_TRUE(
            game.playMove(legal[varied ? static_cast<std::size_t>(i * 3 + 1) % legal.size() : 0]));
    }
}

SaveData saveOf(Game game) {
    SaveData data;
    data.game = std::move(game);
    data.blackName = "Player 1";
    data.redName = "Player 2";
    return data;
}

// The two games must agree on everything the rules or the UI can observe, at the current
// position and all the way through undo and redo.
void expectSameGame(Game expected, Game actual) {
    EXPECT_EQ(actual.initialState().board, expected.initialState().board);
    EXPECT_EQ(actual.initialState().sideToMove, expected.initialState().sideToMove);
    EXPECT_EQ(actual.initialState().noProgressPlies, expected.initialState().noProgressPlies);
    ASSERT_EQ(actual.recordedMoves().size(), expected.recordedMoves().size());
    for (std::size_t i = 0; i < expected.recordedMoves().size(); ++i) {
        EXPECT_EQ(actual.recordedMoves()[i], expected.recordedMoves()[i]);
    }
    ASSERT_EQ(actual.appliedCount(), expected.appliedCount());

    // Walk back to the start and forward again, comparing at every step.
    for (int pass = 0; pass < 2; ++pass) {
        for (;;) {
            EXPECT_EQ(actual.board(), expected.board());
            EXPECT_EQ(actual.sideToMove(), expected.sideToMove());
            EXPECT_EQ(actual.status(), expected.status());
            EXPECT_EQ(actual.endReason(), expected.endReason());
            EXPECT_EQ(actual.turnState().noProgressPlies, expected.turnState().noProgressPlies);
            EXPECT_EQ(actual.canUndo(), expected.canUndo());
            EXPECT_EQ(actual.canRedo(), expected.canRedo());
            EXPECT_EQ(actual.legalMoves(), expected.legalMoves());
            EXPECT_EQ(actual.earlierPositions().size(), expected.earlierPositions().size());
            const bool moved = pass == 0 ? expected.undo() : expected.redo();
            ASSERT_EQ(pass == 0 ? actual.undo() : actual.redo(), moved);
            if (!moved) {
                break;
            }
        }
    }
}

void expectRoundTrip(const SaveData& data) {
    const LoadResult loaded = parseGame(serializeGame(data));
    ASSERT_TRUE(loaded.data.has_value()) << loaded.error;
    EXPECT_TRUE(loaded.error.empty());
    EXPECT_EQ(loaded.data->blackName, data.blackName);
    EXPECT_EQ(loaded.data->redName, data.redName);
    EXPECT_EQ(loaded.data->computer.has_value(), data.computer.has_value());
    if (data.computer) {
        EXPECT_EQ(loaded.data->computer->side, data.computer->side);
        EXPECT_EQ(loaded.data->computer->difficulty, data.computer->difficulty);
    }
    expectSameGame(data.game, loaded.data->game);
}

// The save text of a small valid game, as JSON for tests to damage.
Json validJson() {
    Game game;
    playTurns(game, 4);
    return Json::parse(serializeGame(saveOf(game)));
}

std::string refusal(const Json& json) {
    const LoadResult result = parseGame(json.dump());
    EXPECT_FALSE(result.data.has_value()) << json.dump(1);
    EXPECT_FALSE(result.error.empty());
    return result.error;
}

// ---- Round trips ----

TEST(PersistenceTest, RoundTripsANewGameAndAGameInProgress) {
    expectRoundTrip(saveOf(Game()));

    Game game;
    playTurns(game, 11);
    expectRoundTrip(saveOf(game));
}

TEST(PersistenceTest, RoundTripsTheRedoBranchSoUndoAndRedoStillWork) {
    Game game;
    playTurns(game, 8);
    ASSERT_TRUE(game.undo());
    ASSERT_TRUE(game.undo());
    ASSERT_TRUE(game.undo());
    ASSERT_TRUE(game.canRedo());
    expectRoundTrip(saveOf(game));

    // Undone all the way, and fully applied, are the two extremes of the same timeline.
    while (game.undo()) {}
    expectRoundTrip(saveOf(game));
}

TEST(PersistenceTest, RoundTripsCapturesMultiJumpsAndPromotions) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));  // jumps twice: (2,1) -> (4,3) -> (6,5)
    board.setPiece(at(3, 2), man(Side::Red));
    board.setPiece(at(5, 4), man(Side::Red));
    board.setPiece(at(5, 6), man(Side::Black));  // a capture that crowns: ends the turn
    board.setPiece(at(6, 7), man(Side::Red));
    board.setPiece(at(1, 4), king(Side::Red));
    board.setPiece(at(6, 1), man(Side::Black));  // an ordinary move that crowns
    Game game(board, Side::Black);

    // Captures are mandatory, so Black takes the double jump, then Red moves, and so on.
    ASSERT_TRUE(playPath(game, { at(2, 1), at(4, 3), at(6, 5) }));
    EXPECT_EQ(game.board().countPieces(Side::Red), 2);
    playTurns(game, 6);
    ASSERT_GE(game.appliedCount(), 3u);
    expectRoundTrip(saveOf(game));
}

TEST(PersistenceTest, RoundTripsAPromotionByCaptureAndByAnOrdinaryMove) {
    Board board;
    board.setPiece(at(5, 2), man(Side::Black));
    board.setPiece(at(6, 3), man(Side::Red));
    board.setPiece(at(1, 6), king(Side::Red));
    board.setPiece(at(1, 0), man(Side::Black));
    Game capture(board, Side::Black);
    ASSERT_TRUE(playPath(capture, { at(5, 2), at(7, 4) }));
    ASSERT_TRUE(capture.lastMove() != nullptr);
    EXPECT_TRUE(capture.lastMove()->promoted);
    expectRoundTrip(saveOf(capture));

    Board quiet;
    quiet.setPiece(at(6, 1), man(Side::Black));
    quiet.setPiece(at(2, 5), king(Side::Red));
    Game ordinary(quiet, Side::Black);
    ASSERT_TRUE(playPath(ordinary, { at(6, 1), at(7, 0) }));
    EXPECT_TRUE(ordinary.lastMove()->promoted);
    expectRoundTrip(saveOf(ordinary));
}

// Two Black kings against one Red king, each side stepping out and back so that positions
// recur every four plies.
Game shuffleGame(int plies) {
    Board board;
    board.setPiece(at(0, 1), king(Side::Black));
    board.setPiece(at(3, 4), king(Side::Black));
    board.setPiece(at(7, 6), king(Side::Red));
    Game game(board, Side::Red);
    const std::vector<std::vector<Square>> cycle = { { at(7, 6), at(6, 7) },
                                                     { at(0, 1), at(1, 0) },
                                                     { at(6, 7), at(7, 6) },
                                                     { at(1, 0), at(0, 1) } };
    for (int i = 0; i < plies; ++i) {
        EXPECT_TRUE(playPath(game, cycle[static_cast<std::size_t>(i % 4)]));
    }
    return game;
}

TEST(PersistenceTest, RoundTripsRepetitionHistorySoTheThirdOccurrenceStillDraws) {
    Game game = shuffleGame(7);  // the next move back would repeat the position a third time
    ASSERT_EQ(game.status(), GameStatus::Ongoing);
    expectRoundTrip(saveOf(game));

    const LoadResult loaded = parseGame(serializeGame(saveOf(game)));
    ASSERT_TRUE(loaded.data.has_value());
    Game restored = loaded.data->game;
    ASSERT_TRUE(playPath(restored, { at(1, 0), at(0, 1) }));
    EXPECT_EQ(restored.status(), GameStatus::Draw);
    EXPECT_EQ(restored.endReason(), EndReason::Repetition);
}

TEST(PersistenceTest, RoundTripsGamesThatAreOver) {
    Game repetition = shuffleGame(8);
    ASSERT_EQ(repetition.status(), GameStatus::Draw);
    expectRoundTrip(saveOf(repetition));

    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    Game won(board, Side::Black);
    ASSERT_TRUE(playPath(won, { at(2, 1), at(4, 3) }));
    ASSERT_EQ(won.status(), GameStatus::BlackWins);
    expectRoundTrip(saveOf(won));

    Board kings;
    kings.setPiece(at(0, 1), king(Side::Black));
    kings.setPiece(at(7, 6), king(Side::Red));
    Game noProgress(kings, Side::Black, 79);
    ASSERT_TRUE(playPath(noProgress, { at(0, 1), at(1, 0) }));
    ASSERT_EQ(noProgress.status(), GameStatus::Draw);
    EXPECT_EQ(noProgress.endReason(), EndReason::NoProgress);
    expectRoundTrip(saveOf(noProgress));
}

TEST(PersistenceTest, RoundTripsASeededNoProgressCounter) {
    Board board;
    board.setPiece(at(0, 1), king(Side::Black));
    board.setPiece(at(7, 6), king(Side::Red));
    Game game(board, Side::Black, 40);
    playTurns(game, 3);
    expectRoundTrip(saveOf(game));

    const LoadResult loaded = parseGame(serializeGame(saveOf(game)));
    ASSERT_TRUE(loaded.data.has_value());
    EXPECT_EQ(loaded.data->game.turnState().noProgressPlies, 43);
}

TEST(PersistenceTest, RoundTripsTheModeNamesAndComputerOpponent) {
    Game game;
    playTurns(game, 3);

    SaveData versusComputer = saveOf(game);
    versusComputer.computer = ComputerOpponent{ Side::Black, Difficulty::Hard };
    versusComputer.blackName = "Computer (Hard)";
    versusComputer.redName = "Zoë \"the\" \\ Réd";
    expectRoundTrip(versusComputer);

    SaveData local = saveOf(game);
    local.blackName = "";
    expectRoundTrip(local);

    for (const Difficulty difficulty : { Difficulty::Easy, Difficulty::Medium, Difficulty::Hard }) {
        for (const Side side : { Side::Black, Side::Red }) {
            SaveData data = saveOf(game);
            data.computer = ComputerOpponent{ side, difficulty };
            expectRoundTrip(data);
        }
    }
}

TEST(PersistenceTest, TheSaveIsReadableJsonWithAVersion) {
    const Json json = Json::parse(serializeGame(saveOf(Game())));
    EXPECT_EQ(json.at("version"), kSaveVersion);
    EXPECT_EQ(json.at("mode"), "local");
    EXPECT_EQ(json.at("status"), "ongoing");
    EXPECT_EQ(json.at("start").at("board").size(), 8u);
    EXPECT_EQ(json.at("start").at("board")[0], ".b.b.b.b");
    EXPECT_EQ(json.at("start").at("board")[7], "r.r.r.r.");
    EXPECT_TRUE(json.at("moves").empty());
}

TEST(PersistenceTest, UnknownExtraFieldsAreIgnored) {
    Json json = validJson();
    json["somethingNew"] = { { "a", 1 } };
    json["players"]["nickname"] = "x";
    EXPECT_TRUE(parseGame(json.dump()).data.has_value());
}

// ---- Refusals ----

TEST(PersistenceTest, RefusesTextThatIsNotAGame) {
    for (const std::string text : { "", "   ", "not json", "{", "[", "[]", "null", "42", "\"x\"",
                                    "{}", "{\"version\": 1}" }) {
        const LoadResult result = parseGame(text);
        EXPECT_FALSE(result.data.has_value()) << text;
        EXPECT_FALSE(result.error.empty()) << text;
    }
}

TEST(PersistenceTest, RefusesATruncatedFile) {
    const std::string text = serializeGame(saveOf(Game()));
    for (const std::size_t keep : { text.size() / 2, text.size() - 3, std::size_t{ 1 } }) {
        EXPECT_FALSE(parseGame(text.substr(0, keep)).data.has_value()) << keep;
    }
}

TEST(PersistenceTest, RefusesAnyOtherVersionWithAClearMessage) {
    for (const Json& version : { Json(0), Json(2), Json(999), Json(-1), Json("1"), Json(1.5),
                                 Json(true), Json(nullptr) }) {
        Json json = validJson();
        json["version"] = version;
        EXPECT_NE(refusal(json).find("version"), std::string::npos) << version.dump();
    }
}

TEST(PersistenceTest, RefusesAMissingField) {
    for (const char* key :
         { "version", "mode", "players", "start", "moves", "applied", "status" }) {
        Json json = validJson();
        json.erase(key);
        EXPECT_NE(refusal(json).find(key), std::string::npos) << key;
    }
    for (const char* key : { "sideToMove", "noProgressPlies", "board" }) {
        Json json = validJson();
        json["start"].erase(key);
        refusal(json);
    }
    for (const char* key : { "black", "red" }) {
        Json json = validJson();
        json["players"].erase(key);
        refusal(json);
    }
}

TEST(PersistenceTest, RefusesAComputerGameWithoutItsOpponent) {
    Json json = validJson();
    json["mode"] = "computer";
    refusal(json);  // no "computer" section

    json["computer"] = { { "side", "red" } };
    refusal(json);
    json["computer"] = { { "side", "green" }, { "difficulty", "easy" } };
    refusal(json);
    json["computer"] = { { "side", "red" }, { "difficulty", "impossible" } };
    refusal(json);
    json["computer"] = { { "side", "red" }, { "difficulty", "easy" } };
    EXPECT_TRUE(parseGame(json.dump()).data.has_value());

    json["mode"] = "online";
    refusal(json);
}

TEST(PersistenceTest, RefusesFieldsOfTheWrongType) {
    const std::vector<std::pair<std::string, Json>> damage = {
        { "mode", 3 },      { "players", "x" }, { "start", 1 },      { "moves", "none" },
        { "moves", 4 },     { "applied", "0" }, { "applied", 1.5 },  { "applied", -1 },
        { "applied", 999 }, { "status", 1 },    { "status", "won" },
    };
    for (const auto& [key, value] : damage) {
        Json json = validJson();
        json[key] = value;
        refusal(json);
    }
}

TEST(PersistenceTest, RefusesInvalidNames) {
    Json json = validJson();
    json["players"]["black"] = 7;
    refusal(json);

    json = validJson();
    json["players"]["red"] = std::string(kMaxNameBytes + 1, 'x');
    refusal(json);

    json = validJson();
    json["players"]["red"] = std::string(kMaxNameBytes, 'x');
    EXPECT_TRUE(parseGame(json.dump()).data.has_value());
}

TEST(PersistenceTest, RefusesAnInvalidStartingPosition) {
    const std::vector<std::vector<std::string>> boards = {
        {},  // no rows
        { ".b.b.b.b", "b.b.b.b.", ".b.b.b.b", "........", "........", "r.r.r.r.",
          ".r.r.r.r" },  // 7 rows
        { ".b.b.b.", "b.b.b.b.", ".b.b.b.b", "........", "........", "r.r.r.r.", ".r.r.r.r",
          "r.r.r.r." },  // short row
        { ".b.b.b.b", "b.b.b.b.", ".b.b.b.b", "........", "........", "r.r.r.r.", ".r.r.r.r",
          "r.r.r.rx" },  // bad character
        { "b.......", "........", "........", "........", "........", "........", "........",
          "........" },  // light square
        { "........", "........", "........", "........", "........", "........", "........",
          ".b......" },  // man on its crowning rank... (7,1)
        { ".r......", "........", "........", "........", "........", "........", "........",
          "........" },  // Red man on row 0
        { ".b.b.b.b", "b.b.b.b.", ".b.b.b.b", "b.b.b.b.", "........", "r.r.r.r.", ".r.r.r.r",
          "r.r.r.r." },  // 16 Black
    };
    for (const auto& rows : boards) {
        Json json = validJson();
        json["start"]["board"] = rows;
        refusal(json);
    }

    Json notStrings = validJson();
    notStrings["start"]["board"] = Json::array({ 1, 2, 3, 4, 5, 6, 7, 8 });
    refusal(notStrings);
}

TEST(PersistenceTest, RefusesAnInvalidSideOrCounterAtTheStart) {
    for (const char* side : { "green", "", "Black" }) {
        Json json = validJson();
        json["start"]["sideToMove"] = side;
        refusal(json);
    }
    for (const Json& counter : { Json(-1), Json(81), Json("0"), Json(0.5), Json(nullptr) }) {
        Json json = validJson();
        json["start"]["noProgressPlies"] = counter;
        refusal(json);
    }
}

TEST(PersistenceTest, RefusesTurnsThatAreNotLegal) {
    Json json = validJson();
    ASSERT_GE(json["moves"].size(), 2u);

    Json wrongPiece = json;
    wrongPiece["moves"][1] = Json::array({ Json::array({ 4, 3 }), Json::array({ 5, 4 }) });
    EXPECT_NE(refusal(wrongPiece).find("turn 2"), std::string::npos);

    Json teleport = json;
    teleport["moves"][0] = Json::array({ Json::array({ 2, 1 }), Json::array({ 6, 5 }) });
    EXPECT_NE(refusal(teleport).find("turn 1"), std::string::npos);

    // An ordinary move where the rules force a capture, and a capture path cut short.
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    board.setPiece(at(5, 4), man(Side::Red));
    board.setPiece(at(0, 5), king(Side::Black));
    Game game(board, Side::Black);
    ASSERT_TRUE(playPath(game, { at(2, 1), at(4, 3), at(6, 5) }));
    Json capture = Json::parse(serializeGame(saveOf(game)));
    Json prefix = capture;
    prefix["moves"][0] = Json::array({ Json::array({ 2, 1 }), Json::array({ 4, 3 }) });
    refusal(prefix);
    Json ignoresCapture = capture;
    ignoresCapture["moves"][0] = Json::array({ Json::array({ 0, 5 }), Json::array({ 1, 4 }) });
    refusal(ignoresCapture);
}

TEST(PersistenceTest, RefusesMalformedTurns) {
    const std::vector<Json> turns = {
        Json::array(),                                                  // empty
        Json::array({ Json::array({ 2, 1 }) }),                         // one square
        Json::array({ Json::array({ 2, 1 }), Json::array({ 9, 9 }) }),  // off the board
        Json::array({ Json::array({ 2, 1 }), Json::array({ -1, 0 }) }),
        Json::array({ Json::array({ 2, 1 }), Json::array({ 3 }) }),       // short square
        Json::array({ Json::array({ 2, 1 }), Json::array({ "3", 2 }) }),  // text coordinates
        Json::array({ Json::array({ 2, 1 }), Json::array({ 3.5, 2 }) }),
        "2-3",
        7,
        nullptr,
    };
    for (const Json& turn : turns) {
        Json json = validJson();
        json["moves"][0] = turn;
        refusal(json);
    }
}

TEST(PersistenceTest, RefusesTurnsPlayedAfterTheGameEnded) {
    Json json = Json::parse(serializeGame(saveOf(shuffleGame(8))));  // drawn on the last turn
    json["moves"].push_back(Json::array({ Json::array({ 0, 1 }), Json::array({ 1, 0 }) }));
    json["applied"] = json["moves"].size();
    refusal(json);
}

TEST(PersistenceTest, RefusesAStoredResultThatContradictsTheTurns) {
    Json json = validJson();
    json["status"] = "red_wins";
    EXPECT_NE(refusal(json).find("result"), std::string::npos);

    // Cutting the timeline short without updating the result is also caught.
    Json drawn = Json::parse(serializeGame(saveOf(shuffleGame(8))));
    drawn["applied"] = 7;
    refusal(drawn);
}

TEST(PersistenceTest, RefusesTooManyTurns) {
    Json json = validJson();
    Json many = Json::array();
    for (int i = 0; i < 5001; ++i) {
        many.push_back(Json::array({ Json::array({ 2, 1 }), Json::array({ 3, 2 }) }));
    }
    json["moves"] = many;
    json["applied"] = 0;
    refusal(json);
}

// ---- Files ----

class PersistenceFileTest : public ::testing::Test {
protected:
    void SetUp() override {
        directory_ = std::filesystem::temp_directory_path() /
                     ("royal-checkers-test-" + std::to_string(std::rand()) + "-" +
                      ::testing::UnitTest::GetInstance()->current_test_info()->name());
        std::filesystem::remove_all(directory_);
    }
    void TearDown() override { std::filesystem::remove_all(directory_); }

    std::filesystem::path directory_;
};

TEST_F(PersistenceFileTest, SavesAndLoadsAFileCreatingItsDirectory) {
    const std::filesystem::path path = directory_ / "nested" / "save.json";
    Game game;
    playTurns(game, 5);

    EXPECT_FALSE(saveGameToFile(path, saveOf(game)).has_value());
    EXPECT_TRUE(std::filesystem::exists(path));
    EXPECT_FALSE(std::filesystem::exists(path.string() + ".tmp"));

    const LoadResult loaded = loadGameFromFile(path);
    ASSERT_TRUE(loaded.data.has_value()) << loaded.error;
    expectSameGame(game, loaded.data->game);
}

TEST_F(PersistenceFileTest, SavingAgainReplacesTheEarlierSave) {
    const std::filesystem::path path = directory_ / "save.json";
    Game game;
    playTurns(game, 2);
    ASSERT_FALSE(saveGameToFile(path, saveOf(game)).has_value());
    playTurns(game, 4);
    ASSERT_FALSE(saveGameToFile(path, saveOf(game)).has_value());

    const LoadResult loaded = loadGameFromFile(path);
    ASSERT_TRUE(loaded.data.has_value());
    EXPECT_EQ(loaded.data->game.appliedCount(), game.appliedCount());
    EXPECT_FALSE(std::filesystem::exists(path.string() + ".tmp"));
}

TEST_F(PersistenceFileTest, AFailedWriteLeavesTheEarlierSaveIntact) {
    const std::filesystem::path path = directory_ / "save.json";
    Game game;
    playTurns(game, 3);
    ASSERT_FALSE(saveGameToFile(path, saveOf(game)).has_value());
    std::ifstream before(path);
    const std::string original((std::istreambuf_iterator<char>(before)),
                               std::istreambuf_iterator<char>());

    // A directory squatting on the temporary file's name makes the write fail.
    std::filesystem::create_directory(path.string() + ".tmp");
    Game other;
    playTurns(other, 9);
    EXPECT_TRUE(saveGameToFile(path, saveOf(other)).has_value());

    std::ifstream after(path);
    const std::string kept((std::istreambuf_iterator<char>(after)),
                           std::istreambuf_iterator<char>());
    EXPECT_EQ(kept, original);
    EXPECT_TRUE(loadGameFromFile(path).data.has_value());
}

TEST_F(PersistenceFileTest, SavingWhereNoDirectoryCanExistFailsWithAMessage) {
    std::filesystem::create_directories(directory_);
    const std::filesystem::path blocker = directory_ / "file";
    std::ofstream(blocker) << "x";
    const auto error = saveGameToFile(blocker / "save.json", saveOf(Game()));
    ASSERT_TRUE(error.has_value());
    EXPECT_FALSE(error->empty());
}

TEST_F(PersistenceFileTest, LoadingRefusesMissingOversizedAndUnreadableFiles) {
    std::filesystem::create_directories(directory_);

    const LoadResult missing = loadGameFromFile(directory_ / "none.json");
    EXPECT_FALSE(missing.data.has_value());
    EXPECT_EQ(missing.error.rfind("No saved game", 0), 0u);
    EXPECT_TRUE(missing.missing);

    const LoadResult folder = loadGameFromFile(directory_);
    EXPECT_FALSE(folder.data.has_value());

    const std::filesystem::path big = directory_ / "big.json";
    std::ofstream(big) << std::string(kMaxSaveBytes + 1, ' ');
    EXPECT_FALSE(loadGameFromFile(big).data.has_value());

    const std::filesystem::path junk = directory_ / "junk.json";
    std::ofstream(junk) << "this is not a save";
    const LoadResult result = loadGameFromFile(junk);
    EXPECT_FALSE(result.data.has_value());
    EXPECT_FALSE(result.error.empty());

    const std::filesystem::path empty = directory_ / "empty.json";
    std::ofstream(empty).flush();
    EXPECT_FALSE(loadGameFromFile(empty).data.has_value());
}

TEST(PersistenceTest, TheDefaultSaveIsInApplicationSupport) {
    const char* original = std::getenv("HOME");
    const std::string saved = original != nullptr ? original : "";
    setenv("HOME", "/Users/example", 1);
    EXPECT_EQ(defaultSavePath(),
              std::filesystem::path("/Users/example/Library/Application Support/Royal Checkers/"
                                    "save.json"));
    setenv("HOME", "", 1);
    EXPECT_TRUE(defaultSavePath().empty());
    if (original != nullptr) {
        setenv("HOME", saved.c_str(), 1);
    } else {
        unsetenv("HOME");
    }
}

// ---- Compatibility ----

// tests/data/save_v1.json was written by version 1 of the format and is never regenerated. If
// either assertion here fails, an existing player's saved game would no longer load or would be
// rewritten differently: bump kSaveVersion and add a migration instead of editing the fixture.
TEST(PersistenceCompatibilityTest, ALegacyVersionOneSaveStillLoadsWithEverythingIntact) {
    const LoadResult loaded =
        loadGameFromFile(std::filesystem::path(ROYAL_CHECKERS_TEST_DATA_DIR) / "save_v1.json");
    ASSERT_TRUE(loaded.data.has_value()) << loaded.error;
    const SaveData& data = *loaded.data;

    ASSERT_TRUE(data.computer.has_value());
    EXPECT_EQ(data.computer->side, Side::Black);
    EXPECT_EQ(data.computer->difficulty, Difficulty::Hard);
    EXPECT_EQ(data.blackName, "Computer (Hard)");
    EXPECT_EQ(data.redName, "Ada");

    const Game& game = data.game;
    EXPECT_EQ(game.initialState().noProgressPlies, 12);
    EXPECT_EQ(game.recordedMoves().size(), 5u);
    EXPECT_EQ(game.appliedCount(), 4u);
    EXPECT_TRUE(game.canRedo());  // the undone fifth turn is still there
    EXPECT_EQ(game.status(), GameStatus::Ongoing);
    // The first turn is a capture that crowns, so the crowning reset the no-progress counter.
    EXPECT_TRUE(game.recordedMoves().front().promoted);
    EXPECT_EQ(game.recordedMoves().front().captured.size(), 1u);
    EXPECT_LE(game.turnState().noProgressPlies, 4);
}

TEST(PersistenceCompatibilityTest, ALegacyVersionOneSaveIsWrittenBackUnchanged) {
    const std::filesystem::path path =
        std::filesystem::path(ROYAL_CHECKERS_TEST_DATA_DIR) / "save_v1.json";
    std::ifstream in(path, std::ios::binary);
    const std::string original((std::istreambuf_iterator<char>(in)),
                               std::istreambuf_iterator<char>());
    ASSERT_FALSE(original.empty());
    const LoadResult loaded = parseGame(original);
    ASSERT_TRUE(loaded.data.has_value()) << loaded.error;
    EXPECT_EQ(serializeGame(*loaded.data), original);
}

}  // namespace
}  // namespace checkers
