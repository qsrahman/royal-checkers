#include "ui/sound.h"

#include <algorithm>

namespace checkers {

SoundCue cueFor(const Move& move, GameStatus statusAfter) noexcept {
    if (statusAfter != GameStatus::Ongoing) {
        return SoundCue::GameEnd;
    }
    if (move.promoted) {
        return SoundCue::Promotion;
    }
    return move.captured.empty() ? SoundCue::Move : SoundCue::Capture;
}

const char* soundFileName(SoundCue cue) noexcept {
    switch (cue) {
        case SoundCue::Move:
            return "move.wav";
        case SoundCue::Capture:
            return "capture.wav";
        case SoundCue::Promotion:
            return "promotion.wav";
        case SoundCue::GameEnd:
            return "game_end.wav";
    }
    return "move.wav";
}

double soundGain(int volumePercent) noexcept {
    const double linear = std::clamp(volumePercent, 0, 100) / 100.0;
    return linear * linear;
}

}  // namespace checkers
