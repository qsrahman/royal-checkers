#pragma once

#include <algorithm>
#include <cmath>

namespace checkers {

// Where a piece sliding along a path of `segments` steps is after `elapsedMs`. Wx-free so the
// timing can be unit tested; the panel only turns it into pixels.
struct SlideProgress {
    int segment = 0;        // index of the step being traveled, clamped to the last step
    double fraction = 0.0;  // 0..1 progress along that step
    bool finished = false;
};

inline SlideProgress slideProgress(double elapsedMs, int segments, double msPerSegment) {
    SlideProgress progress;
    const double total = segments * msPerSegment;
    if (segments <= 0 || elapsedMs >= total) {
        progress.segment = std::max(0, segments - 1);
        progress.fraction = 1.0;
        progress.finished = true;
        return progress;
    }
    const double position = std::max(0.0, elapsedMs) / msPerSegment;
    progress.segment = static_cast<int>(std::floor(position));
    progress.fraction = position - progress.segment;
    return progress;
}

// Ease in and out so a step starts and stops smoothly.
inline double easeInOut(double t) noexcept {
    return t * t * (3.0 - 2.0 * t);
}

}  // namespace checkers
