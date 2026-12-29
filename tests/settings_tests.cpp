#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "storage/settings.h"

namespace checkers {
namespace {

using Json = nlohmann::ordered_json;

Json validJson() {
    return Json::parse(serializeSettings(Settings{}));
}

SettingsResult parse(const Json& json) {
    return parseSettings(json.dump());
}

void expectRefused(const Json& json) {
    const SettingsResult result = parse(json);
    EXPECT_FALSE(result.error.empty()) << json.dump();
    // A refusal yields the defaults, never a half-read value.
    EXPECT_EQ(result.settings.soundMuted, Settings{}.soundMuted);
    EXPECT_EQ(result.settings.soundVolume, Settings{}.soundVolume);
}

TEST(SettingsTest, DefaultsAreSoundOnAtMostlyFullVolume) {
    const Settings defaults;
    EXPECT_FALSE(defaults.soundMuted);
    EXPECT_GT(defaults.soundVolume, 0);
    EXPECT_LE(defaults.soundVolume, kMaxVolume);
}

TEST(SettingsTest, RoundTripsEveryCombination) {
    for (const bool muted : { false, true }) {
        for (const int volume : { 0, 1, 50, 99, kMaxVolume }) {
            Settings settings;
            settings.soundMuted = muted;
            settings.soundVolume = volume;
            const SettingsResult result = parseSettings(serializeSettings(settings));
            EXPECT_TRUE(result.error.empty()) << result.error;
            EXPECT_EQ(result.settings.soundMuted, muted);
            EXPECT_EQ(result.settings.soundVolume, volume);
        }
    }
}

TEST(SettingsTest, TheFileIsReadableJsonWithAVersion) {
    const Json json = validJson();
    EXPECT_EQ(json.at("version"), kSettingsVersion);
    EXPECT_EQ(json.at("sound").at("muted"), false);
    EXPECT_EQ(json.at("sound").at("volume"), Settings{}.soundVolume);
}

TEST(SettingsTest, UnknownExtraFieldsAreIgnored) {
    Json json = validJson();
    json["theme"] = "dark";
    json["sound"]["pitch"] = 3;
    EXPECT_TRUE(parse(json).error.empty());
}

TEST(SettingsTest, RefusesTextThatIsNotSettings) {
    for (const std::string text : { "", "not json", "{", "[]", "null", "7", "{}" }) {
        EXPECT_FALSE(parseSettings(text).error.empty()) << text;
    }
}

TEST(SettingsTest, RefusesAnyOtherVersion) {
    for (const Json& version :
         { Json(0), Json(2), Json(-1), Json("1"), Json(1.5), Json(nullptr) }) {
        Json json = validJson();
        json["version"] = version;
        expectRefused(json);
    }
}

TEST(SettingsTest, RefusesMissingAndMistypedFields) {
    Json json = validJson();
    json.erase("version");
    expectRefused(json);

    json = validJson();
    json.erase("sound");
    expectRefused(json);

    json = validJson();
    json["sound"] = "loud";
    expectRefused(json);

    json = validJson();
    json["sound"].erase("muted");
    expectRefused(json);

    json = validJson();
    json["sound"].erase("volume");
    expectRefused(json);

    for (const Json& muted : { Json(1), Json("yes"), Json(nullptr) }) {
        json = validJson();
        json["sound"]["muted"] = muted;
        expectRefused(json);
    }
    for (const Json& volume :
         { Json(-1), Json(101), Json(1000), Json(50.5), Json("50"), Json(true), Json(nullptr) }) {
        json = validJson();
        json["sound"]["volume"] = volume;
        expectRefused(json);
    }
}

class SettingsFileTest : public ::testing::Test {
protected:
    void SetUp() override {
        directory_ = std::filesystem::temp_directory_path() /
                     ("royal-checkers-settings-" + std::to_string(std::rand()) + "-" +
                      ::testing::UnitTest::GetInstance()->current_test_info()->name());
        std::filesystem::remove_all(directory_);
    }
    void TearDown() override { std::filesystem::remove_all(directory_); }

    std::filesystem::path directory_;
};

TEST_F(SettingsFileTest, SavesAndLoadsCreatingItsDirectory) {
    const std::filesystem::path path = directory_ / "nested" / "settings.json";
    Settings settings;
    settings.soundMuted = true;
    settings.soundVolume = 33;
    EXPECT_FALSE(saveSettingsToFile(path, settings).has_value());
    EXPECT_FALSE(std::filesystem::exists(path.string() + ".tmp"));

    const SettingsResult loaded = loadSettingsFromFile(path);
    EXPECT_TRUE(loaded.error.empty());
    EXPECT_TRUE(loaded.settings.soundMuted);
    EXPECT_EQ(loaded.settings.soundVolume, 33);
}

TEST_F(SettingsFileTest, AMissingFileIsTheDefaultsWithoutAnError) {
    const SettingsResult result = loadSettingsFromFile(directory_ / "none.json");
    EXPECT_TRUE(result.error.empty());
    EXPECT_EQ(result.settings.soundVolume, Settings{}.soundVolume);
}

TEST_F(SettingsFileTest, ADamagedFileYieldsDefaultsAndAMessageAndIsNotTouched) {
    std::filesystem::create_directories(directory_);
    const std::filesystem::path path = directory_ / "settings.json";
    std::ofstream(path) << "{ broken";

    const SettingsResult result = loadSettingsFromFile(path);
    EXPECT_FALSE(result.error.empty());
    EXPECT_EQ(result.settings.soundVolume, Settings{}.soundVolume);

    std::ifstream in(path);
    const std::string kept((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    EXPECT_EQ(kept, "{ broken");
}

TEST_F(SettingsFileTest, AnOversizedFileIsRefused) {
    std::filesystem::create_directories(directory_);
    const std::filesystem::path path = directory_ / "settings.json";
    std::ofstream(path) << std::string(200 * 1024, ' ');
    EXPECT_FALSE(loadSettingsFromFile(path).error.empty());
}

TEST_F(SettingsFileTest, SavingWithoutALocationFailsWithAMessage) {
    EXPECT_TRUE(saveSettingsToFile({}, Settings{}).has_value());
}

TEST(SettingsTest, TheDefaultPathIsInApplicationSupport) {
    const char* original = std::getenv("HOME");
    const std::string saved = original != nullptr ? original : "";
    setenv("HOME", "/Users/example", 1);
    EXPECT_EQ(defaultSettingsPath(),
              std::filesystem::path("/Users/example/Library/Application Support/Royal Checkers/"
                                    "settings.json"));
    if (original != nullptr) {
        setenv("HOME", saved.c_str(), 1);
    } else {
        unsetenv("HOME");
    }
}

}  // namespace
}  // namespace checkers
