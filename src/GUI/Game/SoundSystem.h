#pragma once
#include <array>
#include <vector>
#include "GUI/Common/Win32Gdi.h"
#include <mmsystem.h>

namespace gameui {

// Procedural sound effects and looping background music (no media files needed).
class SoundSystem {
public:
    void initialize();
    // 0 capture, 1 hurt, 2 dash/pulse, 3 click, 4 pickup/win/start.
    void play(int type) const;
    void toggleMute();
    void shutdown();

private:
    std::array<std::vector<char>, 6> effects_;
    HWAVEOUT musicDevice_{};
    WAVEHDR musicHeader_{};
    std::vector<short> musicSamples_;
    bool muted_ = false;

    void buildEffect(int type);   // builds a short in-memory WAV file
};

}  // namespace gameui
