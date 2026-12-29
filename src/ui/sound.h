#pragma once

#include "game/game.h"

namespace checkers {

enum class SoundCue { Move, Capture, Promotion, GameEnd };

// The sound for a turn that has just been played, given the game's status after it. A finished
// game takes precedence, then crowning, then a capture.
SoundCue cueFor(const Move& move, GameStatus statusAfter) noexcept;

// File name of a cue's sound under assets/sounds.
const char* soundFileName(SoundCue cue) noexcept;

// The playback gain (0 to 1) for a volume setting of 0 to 100. A squared curve makes the slider
// feel even to the ear. Values outside the range are clamped.
double soundGain(int volumePercent) noexcept;

}  // namespace checkers
