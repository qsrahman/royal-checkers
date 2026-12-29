#include "storage/settings.h"

#include <nlohmann/json.hpp>

#include "storage/file_io.h"

namespace checkers {

namespace {

using Json = nlohmann::ordered_json;

constexpr std::size_t kMaxSettingsBytes = 64 * 1024;

SettingsResult refuse(const std::string& message) {
    SettingsResult result;
    result.error = message;
    return result;
}

}  // namespace

std::string serializeSettings(const Settings& settings) {
    Json root;
    root["version"] = kSettingsVersion;
    root["sound"] = { { "muted", settings.soundMuted }, { "volume", settings.soundVolume } };
    return root.dump(1, '\t') + "\n";
}

SettingsResult parseSettings(std::string_view text) {
    const Json root = Json::parse(text.begin(), text.end(), nullptr, false);
    if (root.is_discarded() || !root.is_object()) {
        return refuse("the settings file is not valid JSON");
    }
    const auto version = root.find("version");
    if (version == root.end() || !version->is_number_integer() ||
        version->get<long long>() != kSettingsVersion) {
        return refuse("the settings file is from a different version");
    }
    const auto sound = root.find("sound");
    if (sound == root.end() || !sound->is_object()) {
        return refuse("the settings file has no sound section");
    }
    const auto muted = sound->find("muted");
    const auto volume = sound->find("volume");
    if (muted == sound->end() || !muted->is_boolean() || volume == sound->end() ||
        !volume->is_number_integer() || volume->get<long long>() < 0 ||
        volume->get<long long>() > kMaxVolume) {
        return refuse("the sound settings are missing or out of range");
    }

    SettingsResult result;
    result.settings.soundMuted = muted->get<bool>();
    result.settings.soundVolume = volume->get<int>();
    return result;
}

std::optional<std::string> saveSettingsToFile(const std::filesystem::path& path,
                                              const Settings& settings) {
    return writeFileAtomically(path, serializeSettings(settings));
}

SettingsResult loadSettingsFromFile(const std::filesystem::path& path) {
    const FileText file = readSmallFile(path, kMaxSettingsBytes);
    switch (file.status) {
        case FileText::Status::Missing:
            return {};
        case FileText::Status::Unusable:
            return refuse("the settings file is not usable: " + file.error);
        case FileText::Status::Ok:
            break;
    }
    return parseSettings(file.text);
}

std::filesystem::path defaultSettingsPath() {
    return userDataFile("settings.json");
}

}  // namespace checkers
