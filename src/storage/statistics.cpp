#include "storage/statistics.h"

#include <nlohmann/json.hpp>

#include <utility>

#include "storage/file_io.h"

namespace checkers {

namespace {

using Json = nlohmann::ordered_json;

constexpr std::size_t kMaxStatisticsBytes = 64 * 1024;

StatisticsResult refuse(const std::string& message) {
    StatisticsResult result;
    result.error = message;
    return result;
}

// Reads a non-negative count; false if it is missing, not a whole number, or out of range.
bool readCount(const Json& object, const char* key, int& out) {
    const auto found = object.find(key);
    if (found == object.end() || !found->is_number_integer()) {
        return false;
    }
    const long long value = found->get<long long>();
    if (value < 0 || value > kMaxStatisticCount) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

bool readComputerRecord(const Json& parent, const char* key, ComputerRecord& out) {
    const auto found = parent.find(key);
    return found != parent.end() && found->is_object() && readCount(*found, "wins", out.wins) &&
           readCount(*found, "losses", out.losses) && readCount(*found, "draws", out.draws);
}

Json toJson(const ComputerRecord& record) {
    return { { "wins", record.wins }, { "losses", record.losses }, { "draws", record.draws } };
}

}  // namespace

ComputerRecord& Statistics::vsComputer(Difficulty difficulty) noexcept {
    return const_cast<ComputerRecord&>(std::as_const(*this).vsComputer(difficulty));
}

const ComputerRecord& Statistics::vsComputer(Difficulty difficulty) const noexcept {
    switch (difficulty) {
        case Difficulty::Easy:
            return easy;
        case Difficulty::Medium:
            return medium;
        case Difficulty::Hard:
            break;
    }
    return hard;
}

ComputerRecord Statistics::totalVsComputer() const noexcept {
    ComputerRecord total;
    for (const ComputerRecord* record : { &easy, &medium, &hard }) {
        total.wins += record->wins;
        total.losses += record->losses;
        total.draws += record->draws;
    }
    return total;
}

int Statistics::totalGames() const noexcept {
    return totalVsComputer().games() + local.games();
}

int Statistics::totalDraws() const noexcept {
    return totalVsComputer().draws + local.draws;
}

void recordResult(Statistics& statistics, const std::optional<ComputerOpponent>& computer,
                  GameStatus result) {
    if (result == GameStatus::Ongoing) {
        return;
    }
    if (!computer) {
        switch (result) {
            case GameStatus::BlackWins:
                ++statistics.local.blackWins;
                break;
            case GameStatus::RedWins:
                ++statistics.local.redWins;
                break;
            default:
                ++statistics.local.draws;
                break;
        }
        return;
    }

    ComputerRecord& record = statistics.vsComputer(computer->difficulty);
    if (result == GameStatus::Draw) {
        ++record.draws;
        return;
    }
    const Side winner = result == GameStatus::BlackWins ? Side::Black : Side::Red;
    ++(winner == computer->side ? record.losses : record.wins);
}

std::string serializeStatistics(const Statistics& statistics) {
    Json root;
    root["version"] = kStatisticsVersion;
    root["vsComputer"] = { { "easy", toJson(statistics.easy) },
                           { "medium", toJson(statistics.medium) },
                           { "hard", toJson(statistics.hard) } };
    root["local"] = { { "blackWins", statistics.local.blackWins },
                      { "redWins", statistics.local.redWins },
                      { "draws", statistics.local.draws } };
    return root.dump(1, '\t') + "\n";
}

StatisticsResult parseStatistics(std::string_view text) {
    const Json root = Json::parse(text.begin(), text.end(), nullptr, false);
    if (root.is_discarded() || !root.is_object()) {
        return refuse("the statistics file is not valid JSON");
    }
    const auto version = root.find("version");
    if (version == root.end() || !version->is_number_integer() ||
        version->get<long long>() != kStatisticsVersion) {
        return refuse("the statistics file is from a different version");
    }

    StatisticsResult result;
    Statistics& statistics = result.statistics;
    const auto computer = root.find("vsComputer");
    const auto local = root.find("local");
    const bool valid = computer != root.end() && computer->is_object() &&
                       readComputerRecord(*computer, "easy", statistics.easy) &&
                       readComputerRecord(*computer, "medium", statistics.medium) &&
                       readComputerRecord(*computer, "hard", statistics.hard) &&
                       local != root.end() && local->is_object() &&
                       readCount(*local, "blackWins", statistics.local.blackWins) &&
                       readCount(*local, "redWins", statistics.local.redWins) &&
                       readCount(*local, "draws", statistics.local.draws);
    if (!valid) {
        return refuse("the statistics are missing, incomplete, or out of range");
    }
    return result;
}

std::optional<std::string> saveStatisticsToFile(const std::filesystem::path& path,
                                                const Statistics& statistics) {
    return writeFileAtomically(path, serializeStatistics(statistics));
}

StatisticsResult loadStatisticsFromFile(const std::filesystem::path& path) {
    const FileText file = readSmallFile(path, kMaxStatisticsBytes);
    switch (file.status) {
        case FileText::Status::Missing:
            return {};
        case FileText::Status::Unusable:
            return refuse("the statistics file is not usable: " + file.error);
        case FileText::Status::Ok:
            break;
    }
    return parseStatistics(file.text);
}

std::filesystem::path defaultStatisticsPath() {
    return userDataFile("statistics.json");
}

}  // namespace checkers
