#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace checkers {

// Version written to, and the only one accepted from, a settings file.
inline constexpr int kSettingsVersion = 1;
inline constexpr int kMaxVolume = 100;

struct Settings {
    bool soundMuted = false;
    // 0 to kMaxVolume.
    int soundVolume = 70;
};

std::string serializeSettings(const Settings& settings);

struct SettingsResult {
    // The settings read, or the defaults when the text was refused.
    Settings settings;
    // Why the text was refused; empty when it was accepted.
    std::string error;
};

// Reads and validates settings; malformed, incomplete, or other-version text is refused with a
// message and yields the defaults.
SettingsResult parseSettings(std::string_view text);

// Same atomic write as a saved game. Returns an error message, or nothing on success.
std::optional<std::string> saveSettingsToFile(const std::filesystem::path& path,
                                              const Settings& settings);

// A missing file is not an error: the result is the defaults with no message.
SettingsResult loadSettingsFromFile(const std::filesystem::path& path);

// ~/Library/Application Support/Royal Checkers/settings.json; empty if the home directory is
// unknown.
std::filesystem::path defaultSettingsPath();

}  // namespace checkers
