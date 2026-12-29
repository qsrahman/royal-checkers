#include "ui/sound_player.h"

#import <AppKit/AppKit.h>

#include <array>

namespace checkers {

struct SoundPlayer::Impl {
    // One NSSound per cue, loaded on first use from Contents/Resources/sounds, where CMake copies
    // assets/sounds. A file that cannot be loaded stays nil and is not retried.
    std::array<NSSound*, 4> sounds{};
    std::array<bool, 4> loaded{};
};

SoundPlayer::SoundPlayer() : impl_(std::make_unique<Impl>()) {}
SoundPlayer::~SoundPlayer() = default;

void SoundPlayer::Play(SoundCue cue, const Settings& settings) {
    if (settings.soundMuted || settings.soundVolume == 0) {
        return;
    }
    @autoreleasepool {
        const auto index = static_cast<std::size_t>(cue);
        if (!impl_->loaded[index]) {
            impl_->loaded[index] = true;
            NSString* name = [NSString stringWithUTF8String:soundFileName(cue)];
            NSString* path = [[[NSBundle mainBundle] resourcePath]
                stringByAppendingPathComponent:[@"sounds" stringByAppendingPathComponent:name]];
            impl_->sounds[index] = [[NSSound alloc] initWithContentsOfFile:path byReference:YES];
        }
        NSSound* sound = impl_->sounds[index];
        if (sound == nil) {
            return;
        }
        // Stopping first lets a quick second move restart the sound instead of being ignored.
        [sound stop];
        sound.volume = static_cast<float>(soundGain(settings.soundVolume));
        [sound play];
    }
}

}  // namespace checkers
