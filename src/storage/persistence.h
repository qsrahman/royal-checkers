#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "ai/ai.h"
#include "game/game.h"

namespace checkers {

// Version written to, and the only one accepted from, a save file.
inline constexpr int kSaveVersion = 1;
// Larger files are refused before they are read: a real save is a few kilobytes.
inline constexpr std::size_t kMaxSaveBytes = 1024 * 1024;
inline constexpr std::size_t kMaxNameBytes = 256;

// A game as saved: its whole timeline (so undo and redo still work and the repetition and
// no-progress rules continue correctly) and how it was being played.
struct SaveData {
    Game game;
    // Absent for a game between two people.
    std::optional<ComputerOpponent> computer;
    std::string blackName;
    std::string redName;
};

// The save file as human-readable JSON. It holds the starting position and every recorded turn
// as the squares it visits; the current position, captures, crowning, status and repetition
// history are rebuilt by replaying those turns, so they cannot disagree with the rules.
std::string serializeGame(const SaveData& data);

struct LoadResult {
    std::optional<SaveData> data;
    // Why the text was refused, for display; empty when `data` is set.
    std::string error;
    // True when there was simply no save file, as opposed to one that could not be used.
    bool missing = false;
};

// Reads and validates a save. Anything malformed, incomplete, of another version, or not a
// legal game is refused with a message; nothing else is touched.
LoadResult parseGame(std::string_view text);

// Writes the save through a temporary file in the same directory and renames it into place, so
// a failure leaves any earlier save as it was. Returns an error message, or nothing on success.
std::optional<std::string> saveGameToFile(const std::filesystem::path& path, const SaveData& data);

// A missing file is reported as an error starting with "No saved game".
LoadResult loadGameFromFile(const std::filesystem::path& path);

// ~/Library/Application Support/Royal Checkers/save.json; empty if the home directory is
// unknown.
std::filesystem::path defaultSavePath();

}  // namespace checkers
