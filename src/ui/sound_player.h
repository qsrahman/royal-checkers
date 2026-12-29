#pragma once

#include <memory>

#include "storage/settings.h"
#include "ui/sound.h"

namespace checkers {

// Plays the game's sound effects at the volume in the settings. A missing or unreadable sound file
// means silence, never an error: sound is optional feedback. Implemented with NSSound in
// sound_player.mm because wxSound on macOS can neither play from memory nor set a volume.
class SoundPlayer {
public:
    SoundPlayer();
    ~SoundPlayer();
    SoundPlayer(const SoundPlayer&) = delete;
    SoundPlayer& operator=(const SoundPlayer&) = delete;

    void Play(SoundCue cue, const Settings& settings);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace checkers
