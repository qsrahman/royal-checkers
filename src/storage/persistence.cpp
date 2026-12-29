#include "storage/persistence.h"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace checkers {

namespace {

using Json = nlohmann::ordered_json;

// Thrown inside this file to abandon a load with a message for the user.
class LoadFailure : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

[[noreturn]] void fail(const std::string& message) {
    throw LoadFailure(message);
}

// Anything a game could plausibly need is far below these; they stop absurd files early.
constexpr std::size_t kMaxMoves = 5000;
constexpr int kMaxPiecesPerSide = 12;

const char* sideText(Side side) {
    return side == Side::Black ? "black" : "red";
}

Side parseSide(const std::string& text, const char* what) {
    if (text == "black") {
        return Side::Black;
    }
    if (text == "red") {
        return Side::Red;
    }
    fail(std::string("invalid ") + what + ": \"" + text + "\"");
}

const char* difficultyText(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy:
            return "easy";
        case Difficulty::Medium:
            return "medium";
        case Difficulty::Hard:
            return "hard";
    }
    return "medium";
}

Difficulty parseDifficulty(const std::string& text) {
    for (const Difficulty difficulty : { Difficulty::Easy, Difficulty::Medium, Difficulty::Hard }) {
        if (text == difficultyText(difficulty)) {
            return difficulty;
        }
    }
    fail("invalid difficulty: \"" + text + "\"");
}

const char* statusText(GameStatus status) {
    switch (status) {
        case GameStatus::Ongoing:
            return "ongoing";
        case GameStatus::BlackWins:
            return "black_wins";
        case GameStatus::RedWins:
            return "red_wins";
        case GameStatus::Draw:
            return "draw";
    }
    return "ongoing";
}

// Board rows from the top (Black's back rank): '.' empty, 'b'/'r' men, 'B'/'R' kings.
char pieceChar(const Piece& piece) {
    const bool king = piece.type == PieceType::King;
    if (piece.side == Side::Black) {
        return king ? 'B' : 'b';
    }
    return king ? 'R' : 'r';
}

Json boardToJson(const Board& board) {
    Json rows = Json::array();
    for (int row = 0; row < kBoardSize; ++row) {
        std::string text;
        for (int col = 0; col < kBoardSize; ++col) {
            const auto piece = board.pieceAt(Square{ row, col });
            text += piece.has_value() ? pieceChar(*piece) : '.';
        }
        rows.push_back(text);
    }
    return rows;
}

Json pathToJson(const Move& move) {
    Json path = Json::array();
    path.push_back(Json::array({ move.from.row, move.from.col }));
    for (const Square& landing : move.landings) {
        path.push_back(Json::array({ landing.row, landing.col }));
    }
    return path;
}

// ---- Reading ----

const Json& member(const Json& object, const char* key) {
    if (!object.is_object()) {
        fail(std::string("expected an object holding \"") + key + "\"");
    }
    const auto found = object.find(key);
    if (found == object.end()) {
        fail(std::string("missing \"") + key + "\"");
    }
    return *found;
}

std::string stringMember(const Json& object, const char* key) {
    const Json& value = member(object, key);
    if (!value.is_string()) {
        fail(std::string("\"") + key + "\" must be text");
    }
    return value.get<std::string>();
}

int intMember(const Json& object, const char* key, int minimum, int maximum) {
    const Json& value = member(object, key);
    if (!value.is_number_integer()) {
        fail(std::string("\"") + key + "\" must be a whole number");
    }
    const long long number = value.get<long long>();
    if (number < minimum || number > maximum) {
        fail(std::string("\"") + key + "\" is out of range");
    }
    return static_cast<int>(number);
}

std::string nameMember(const Json& players, const char* key) {
    std::string name = stringMember(players, key);
    if (name.size() > kMaxNameBytes) {
        fail(std::string("the ") + key + " player's name is too long");
    }
    return name;
}

Board boardFromJson(const Json& rows) {
    if (!rows.is_array() || rows.size() != static_cast<std::size_t>(kBoardSize)) {
        fail("\"board\" must list 8 rows");
    }
    Board board;
    int total[2] = { 0, 0 };
    for (int row = 0; row < kBoardSize; ++row) {
        const Json& text = rows[static_cast<std::size_t>(row)];
        if (!text.is_string() ||
            text.get_ref<const std::string&>().size() != static_cast<std::size_t>(kBoardSize)) {
            fail("each board row must be 8 characters");
        }
        const std::string& line = text.get_ref<const std::string&>();
        for (int col = 0; col < kBoardSize; ++col) {
            const char c = line[static_cast<std::size_t>(col)];
            if (c == '.') {
                continue;
            }
            const Square square{ row, col };
            const Side side = (c == 'b' || c == 'B') ? Side::Black : Side::Red;
            const bool king = c == 'B' || c == 'R';
            if (c != 'b' && c != 'B' && c != 'r' && c != 'R') {
                fail(std::string("unknown board character '") + c + "'");
            }
            if (!isPlayableSquare(square)) {
                fail("a piece stands on a light square");
            }
            // A man on its far rank would already have been crowned.
            if (!king && row == (side == Side::Black ? kBoardSize - 1 : 0)) {
                fail("a man stands on its crowning rank");
            }
            board.setPiece(square, Piece{ side, king ? PieceType::King : PieceType::Man });
            ++total[side == Side::Black ? 0 : 1];
        }
    }
    if (total[0] > kMaxPiecesPerSide || total[1] > kMaxPiecesPerSide) {
        fail("a side has more than 12 pieces");
    }
    return board;
}

Square squareFromJson(const Json& value) {
    if (!value.is_array() || value.size() != 2 || !value[0].is_number_integer() ||
        !value[1].is_number_integer()) {
        fail("a square must be [row, column]");
    }
    const long long row = value[0].get<long long>();
    const long long col = value[1].get<long long>();
    if (row < 0 || row >= kBoardSize || col < 0 || col >= kBoardSize) {
        fail("a square is off the board");
    }
    return Square{ static_cast<int>(row), static_cast<int>(col) };
}

// The legal turn that visits exactly these squares. Captures, crowning and everything else
// about it come from the engine, never from the file.
Move legalMoveForPath(const Game& game, const Json& path, std::size_t number) {
    if (!path.is_array() || path.size() < 2) {
        fail("turn " + std::to_string(number) + " must visit at least two squares");
    }
    const Square from = squareFromJson(path[0]);
    std::vector<Square> landings;
    for (std::size_t i = 1; i < path.size(); ++i) {
        landings.push_back(squareFromJson(path[i]));
    }
    for (const Move& move : game.legalMoves()) {
        if (move.from == from && move.landings == landings) {
            return move;
        }
    }
    fail("turn " + std::to_string(number) + " is not a legal turn");
}

SaveData saveFromJson(const Json& root) {
    if (!root.is_object()) {
        fail("the file does not hold a saved game");
    }
    const Json& version = member(root, "version");
    if (!version.is_number_integer() || version.get<long long>() != kSaveVersion) {
        fail("this save was made by a different version of the game and cannot be loaded");
    }

    SaveData data;

    const std::string mode = stringMember(root, "mode");
    if (mode == "computer") {
        const Json& computer = member(root, "computer");
        data.computer =
            ComputerOpponent{ parseSide(stringMember(computer, "side"), "computer side"),
                              parseDifficulty(stringMember(computer, "difficulty")) };
    } else if (mode != "local") {
        fail("invalid mode: \"" + mode + "\"");
    }

    const Json& players = member(root, "players");
    data.blackName = nameMember(players, "black");
    data.redName = nameMember(players, "red");

    const Json& start = member(root, "start");
    const Side first = parseSide(stringMember(start, "sideToMove"), "side to move");
    const int noProgress = intMember(start, "noProgressPlies", 0, kNoProgressDrawPlies);
    Game game(boardFromJson(member(start, "board")), first, noProgress);

    const Json& moves = member(root, "moves");
    if (!moves.is_array() || moves.size() > kMaxMoves) {
        fail("\"moves\" must be a list of turns");
    }
    const int applied = intMember(root, "applied", 0, static_cast<int>(moves.size()));
    for (std::size_t i = 0; i < moves.size(); ++i) {
        if (!game.playMove(legalMoveForPath(game, moves[i], i + 1))) {
            fail("turn " + std::to_string(i + 1) + " cannot be played");
        }
    }
    for (std::size_t i = moves.size(); i > static_cast<std::size_t>(applied); --i) {
        game.undo();
    }

    // The stored status is redundant; if it disagrees with the rules the file was damaged or
    // edited.
    if (stringMember(root, "status") != statusText(game.status())) {
        fail("the stored result does not match the game");
    }

    data.game = std::move(game);
    return data;
}

}  // namespace

std::string serializeGame(const SaveData& data) {
    const Game& game = data.game;
    Json root;
    root["version"] = kSaveVersion;
    root["mode"] = data.computer ? "computer" : "local";
    if (data.computer) {
        root["computer"] = { { "side", sideText(data.computer->side) },
                             { "difficulty", difficultyText(data.computer->difficulty) } };
    }
    root["players"] = { { "black", data.blackName }, { "red", data.redName } };

    const TurnState& initial = game.initialState();
    root["start"] = { { "sideToMove", sideText(initial.sideToMove) },
                      { "noProgressPlies", initial.noProgressPlies },
                      { "board", boardToJson(initial.board) } };

    Json moves = Json::array();
    for (const Move& move : game.recordedMoves()) {
        moves.push_back(pathToJson(move));
    }
    root["moves"] = moves;
    root["applied"] = game.appliedCount();
    root["status"] = statusText(game.status());

    // `replace` keeps an invalid UTF-8 name from making the dump throw.
    return root.dump(1, '\t', false, Json::error_handler_t::replace) + "\n";
}

LoadResult parseGame(std::string_view text) {
    LoadResult result;
    try {
        const Json root = Json::parse(text.begin(), text.end(), nullptr, false);
        if (root.is_discarded()) {
            result.error = "the file is not valid JSON";
            return result;
        }
        result.data = saveFromJson(root);
    } catch (const std::exception& error) {
        result.data.reset();
        result.error = error.what();
    }
    return result;
}

std::optional<std::string> saveGameToFile(const std::filesystem::path& path, const SaveData& data) {
    std::error_code error;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) {
            return "could not create " + path.parent_path().string() + ": " + error.message();
        }
    }

    const std::string text = serializeGame(data);
    std::filesystem::path temporary = path;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        out << text;
        out.flush();
        if (!out) {
            out.close();
            std::filesystem::remove(temporary, error);
            return "could not write " + temporary.string();
        }
    }
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return "could not replace " + path.string() + ": " + error.message();
    }
    return std::nullopt;
}

LoadResult loadGameFromFile(const std::filesystem::path& path) {
    LoadResult result;
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) {
        result.error = "No saved game was found.";
        return result;
    }
    const std::uintmax_t size = std::filesystem::file_size(path, error);
    if (error || size > kMaxSaveBytes) {
        result.error = "the save file is not a usable size";
        return result;
    }
    std::ifstream in(path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) {
        result.error = "the save file could not be read";
        return result;
    }
    return parseGame(text);
}

std::filesystem::path defaultSavePath() {
    const char* home = std::getenv("HOME");
    if (home == nullptr || *home == '\0') {
        return {};
    }
    return std::filesystem::path(home) / "Library" / "Application Support" / "Royal Checkers" /
           "save.json";
}

}  // namespace checkers
