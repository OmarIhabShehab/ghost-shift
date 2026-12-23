#include "GUI/Game/SoundSystem.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "GUI/Game/GameTheme.h"

namespace gameui {

void SoundSystem::initialize() {
    for (int type = 0; type < 6; ++type) buildEffect(type);
    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = 22050;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 2;
    format.nAvgBytesPerSec = 44100;
    musicSamples_.resize(22050 * 8);
    const double notes[] = {220, 261.625, 293.665, 261.625, 196, 246.942, 261.625, 196,
                            220, 261.625, 329.628, 293.665, 196, 246.942, 293.665, 246.942};
    for (std::size_t i = 0; i < musicSamples_.size(); ++i) {
        double t = double(i) / 22050, beat = std::fmod(t, .5), env = std::exp(-beat * 8);
        double melody = std::sin(2 * PI * notes[int(t * 2) % 16] * t) * env;
        double drone = std::sin(2 * PI * 55 * t) + .5 * std::sin(2 * PI * 82.5 * t);
        double fade = std::min({1.0, t * 15, (8 - t) * 15});
        musicSamples_[i] = short((melody * 1000 + drone * 270) * fade);
    }
    if (waveOutOpen(&musicDevice_, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
        musicHeader_.lpData = reinterpret_cast<char*>(musicSamples_.data());
        musicHeader_.dwBufferLength = DWORD(musicSamples_.size() * 2);
        musicHeader_.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
        musicHeader_.dwLoops = 0xffffffff;
        waveOutPrepareHeader(musicDevice_, &musicHeader_, sizeof(musicHeader_));
        waveOutWrite(musicDevice_, &musicHeader_, sizeof(musicHeader_));
    }
}

void SoundSystem::play(int type) const {
    if (!muted_) PlaySoundA(effects_[type % 6].data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

void SoundSystem::toggleMute() {
    muted_ = !muted_;
    if (musicDevice_) {
        if (muted_) waveOutPause(musicDevice_);
        else waveOutRestart(musicDevice_);
    }
    if (muted_) PlaySoundW(nullptr, nullptr, 0);
}

void SoundSystem::shutdown() {
    PlaySoundW(nullptr, nullptr, 0);
    if (musicDevice_) {
        waveOutReset(musicDevice_);
        waveOutUnprepareHeader(musicDevice_, &musicHeader_, sizeof(musicHeader_));
        waveOutClose(musicDevice_);
        musicDevice_ = nullptr;
    }
}

void SoundSystem::buildEffect(int type) {
    int rate = 22050, count = int(rate * (type == 0 ? .35 : .13));
    auto& data = effects_[type];
    data.resize(44 + count * 2);
    auto write = [&](int at, int value, int bytes) {
        for (int i = 0; i < bytes; ++i) data[at + i] = char((value >> (8 * i)) & 255);
    };
    std::memcpy(data.data(), "RIFF", 4);
    write(4, 36 + count * 2, 4);
    std::memcpy(data.data() + 8, "WAVEfmt ", 8);
    write(16, 16, 4);
    write(20, 1, 2);
    write(22, 1, 2);
    write(24, rate, 4);
    write(28, rate * 2, 4);
    write(32, 2, 2);
    write(34, 16, 2);
    std::memcpy(data.data() + 36, "data", 4);
    write(40, count * 2, 4);
    for (int i = 0; i < count; ++i) {
        double t = double(i) / rate, f = type == 0 ? 660 + std::floor(t * 12) * 165 : (type == 1 ? 110 : 440);
        if (type == 2) f = 200 + 1800 * t;
        if (type == 3) f = 880;
        if (type == 4) f = 523 + std::floor(t * 20) * 130;
        double env = std::pow(1 - double(i) / count, 2);
        int sample = int(std::sin(2 * PI * f * t) * env * 4500);
        write(44 + i * 2, sample, 2);
    }
}

}  // namespace gameui
