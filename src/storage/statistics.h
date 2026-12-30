#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "ai/ai.h"
#include "game/game.h"

namespace checkers {

inline constexpr int kStatisticsVersion = 1;
// Far beyond any real total; it only keeps a damaged file from holding absurd counts, and keeps
// the seven of them summable in an int.
inline constexpr int kMaxStatisticCount = 100000000;

// Results against the computer, from the human's point of view.
struct ComputerRecord {
    int wins = 0;
    int losses = 0;
    int draws = 0;

    int games() const noexcept { return wins + losses + draws; }
};

// Results of games between two people at the same computer.
struct LocalRecord {
    int blackWins = 0;
    int redWins = 0;
    int draws = 0;

    int games() const noexcept { return blackWins + redWins + draws; }
};

struct Statistics {
    // Indexed by Difficulty.
    std::array<ComputerRecord, 3> computer;
    LocalRecord local;

    ComputerRecord& vsComputer(Difficulty difficulty) noexcept {
        return computer[static_cast<std::size_t>(difficulty)];
    }
    const ComputerRecord& vsComputer(Difficulty difficulty) const noexcept {
        return computer[static_cast<std::size_t>(difficulty)];
    }

    // All games against the computer, at any difficulty.
    ComputerRecord totalVsComputer() const noexcept;
    // Every finished game, against the computer or not.
    int totalGames() const noexcept;
    // Every drawn game, against the computer or not.
    int totalDraws() const noexcept;
};

// Adds one finished game. `computer` is the opponent of a game against the computer, or nothing
// for a local game. Does nothing if the game is still ongoing.
void recordResult(Statistics& statistics, const std::optional<ComputerOpponent>& computer,
                  GameStatus result);

std::string serializeStatistics(const Statistics& statistics);

struct StatisticsResult {
    // The statistics read; all zero when the text was refused.
    Statistics statistics;
    // Why the text was refused; empty when it was accepted.
    std::string error;
};

// Reads and validates statistics. Malformed, incomplete, out-of-range, or other-version text is
// refused with a message.
StatisticsResult parseStatistics(std::string_view text);

// Same atomic write as a saved game. Returns an error message, or nothing on success.
std::optional<std::string> saveStatisticsToFile(const std::filesystem::path& path,
                                                const Statistics& statistics);

// A missing file is not an error: the result is all zeros with no message. A damaged file is
// reported and is left where it is; the caller decides what to do with it.
StatisticsResult loadStatisticsFromFile(const std::filesystem::path& path);

// ~/Library/Application Support/Royal Checkers/statistics.json; empty if the home directory is
// unknown.
std::filesystem::path defaultStatisticsPath();

}  // namespace checkers
