#include "audio.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace blockheads {

namespace {

constexpr int kSampleRate = 22050;
constexpr double kTwoPi = 6.28318530717958647692;

void AppendLe16(std::vector<std::uint8_t>& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((v >> 8U) & 0xFFU));
}

void AppendLe32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((v >> 8U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((v >> 16U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((v >> 24U) & 0xFFU));
}

std::vector<std::uint8_t> EncodePcmWav(const std::vector<std::int16_t>& samples) {
    const std::uint32_t data_bytes =
        static_cast<std::uint32_t>(samples.size() * sizeof(std::int16_t));
    std::vector<std::uint8_t> wav;
    wav.reserve(44U + data_bytes);
    wav.insert(wav.end(), {'R', 'I', 'F', 'F'});
    AppendLe32(wav, 36U + data_bytes);
    wav.insert(wav.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
    AppendLe32(wav, 16U);   // PCM subchunk size
    AppendLe16(wav, 1U);    // PCM format
    AppendLe16(wav, 1U);    // Mono
    AppendLe32(wav, static_cast<std::uint32_t>(kSampleRate));
    AppendLe32(wav, static_cast<std::uint32_t>(kSampleRate * 2));
    AppendLe16(wav, 2U);    // Block align
    AppendLe16(wav, 16U);   // Bits per sample
    wav.insert(wav.end(), {'d', 'a', 't', 'a'});
    AppendLe32(wav, data_bytes);
    for (const std::int16_t s : samples) {
        AppendLe16(wav, static_cast<std::uint16_t>(s));
    }
    return wav;
}

}  // namespace

void AudioEngine::SetMuted(bool muted) noexcept {
    muted_ = muted;
}

bool AudioEngine::IsMuted() const noexcept {
    return muted_;
}

void AudioEngine::SetVolume(float volume_0_to_1) noexcept {
    volume_ = std::clamp(volume_0_to_1, 0.0F, 1.0F);
}

float AudioEngine::Volume() const noexcept {
    return volume_;
}

void AudioEngine::Trigger(SoundEvent event, int variant) {
    ++total_triggered_;
    if (event == SoundEvent::kPianoPhrase) {
        ++piano_triggered_;
    }
    if (!muted_ && volume_ > 0.01F) {
        pending_.push_back(QueuedSound{event, variant});
    }
}

void AudioEngine::Update(float dt, bool is_underground, bool any_dying) {
    if (dt <= 0.0F) {
        return;
    }
    if (any_dying) {
        warning_timer_ -= dt;
        if (warning_timer_ <= 0.0F) {
            warning_timer_ = 1.6F;
            Trigger(SoundEvent::kDeathWarning, 0);
        }
    } else {
        warning_timer_ = 0.0F;
    }

    piano_timer_ -= dt;
    if (piano_timer_ <= 0.0F) {
        piano_timer_ = is_underground ? 42.0F : 30.0F;
        Trigger(SoundEvent::kPianoPhrase, next_piano_phrase_++);
    }
}

std::vector<QueuedSound> AudioEngine::ConsumeQueue() {
    std::vector<QueuedSound> out = std::move(pending_);
    pending_.clear();
    return out;
}

int AudioEngine::TotalTriggeredCount() const noexcept {
    return total_triggered_;
}

int AudioEngine::PianoPhrasesTriggered() const noexcept {
    return piano_triggered_;
}

std::vector<std::uint8_t> AudioEngine::BuildWavBuffer(SoundEvent event,
                                                    int variant,
                                                    float volume) {
    const float vol = std::clamp(volume, 0.0F, 1.0F);
    double duration = 0.14;
    if (event == SoundEvent::kCraftComplete || event == SoundEvent::kCoinChime ||
        event == SoundEvent::kCreatureTame) {
        duration = 0.28;
    } else if (event == SoundEvent::kDeathWarning) {
        duration = 0.35;
    } else if (event == SoundEvent::kPianoPhrase) {
        duration = 2.40;
    }

    const std::size_t count = static_cast<std::size_t>(duration * kSampleRate);
    std::vector<std::int16_t> samples(count, 0);

    for (std::size_t i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(kSampleRate);
        double sig = 0.0;

        switch (event) {
            case SoundEvent::kMineHit: {
                const double env = std::exp(-t * 28.0);
                sig = std::sin(kTwoPi * (220.0 + 40.0 * (variant % 3)) * t) * env;
                break;
            }
            case SoundEvent::kChopWood: {
                const double env = std::exp(-t * 32.0);
                sig = std::sin(kTwoPi * 165.0 * t) * env;
                break;
            }
            case SoundEvent::kPlaceBlock: {
                const double env = std::exp(-t * 34.0);
                sig = std::sin(kTwoPi * 310.0 * t) * env;
                break;
            }
            case SoundEvent::kCraftComplete: {
                const double env = std::exp(-t * 10.0);
                const double f = (t < 0.12) ? 523.25 : 659.25;
                sig = (std::sin(kTwoPi * f * t) + 0.35 * std::sin(kTwoPi * f * 2.0 * t)) * env;
                break;
            }
            case SoundEvent::kWaterSplash: {
                const double env = std::exp(-t * 16.0);
                sig = std::sin(kTwoPi * (360.0 + 180.0 * std::sin(t * 95.0)) * t) * env * 0.6;
                break;
            }
            case SoundEvent::kCoinChime: {
                const double env = std::exp(-t * 11.0);
                const double f = (t < 0.09) ? 987.77 : 1318.51;
                sig = std::sin(kTwoPi * f * t) * env;
                break;
            }
            case SoundEvent::kDeathWarning: {
                const double env = std::exp(-t * 5.0);
                sig = std::sin(kTwoPi * 293.66 * t) * env * 0.85;
                break;
            }
            case SoundEvent::kCreatureTame: {
                const double env = std::exp(-t * 9.0);
                const double f = (t < 0.14) ? 440.0 : 554.37;
                sig = std::sin(kTwoPi * f * t) * env;
                break;
            }
            case SoundEvent::kPianoPhrase: {
                // Peaceful Erik Satie Gymnopedie No. 1 inspired Gmaj7 -> Dmaj7 arpeggio.
                constexpr std::array<double, 4> kNotesA = {{196.0, 293.66, 369.99, 493.88}};
                constexpr std::array<double, 4> kNotesB = {{146.83, 220.00, 277.18, 369.99}};
                const auto& notes = ((variant % 2) == 0) ? kNotesA : kNotesB;
                for (int n = 0; n < 4; ++n) {
                    const double nt = t - static_cast<double>(n) * 0.55;
                    if (nt >= 0.0) {
                        const double env = std::exp(-nt * 2.2) * (1.0 - std::exp(-nt * 55.0));
                        const double f = notes[static_cast<std::size_t>(n)];
                        sig += (0.42 * std::sin(kTwoPi * f * nt) +
                                0.12 * std::sin(kTwoPi * f * 2.0 * nt)) *
                               env;
                    }
                }
                break;
            }
        }

        const double scaled = std::clamp(sig * static_cast<double>(vol), -1.0, 1.0);
        samples[i] = static_cast<std::int16_t>(scaled * 24000.0);
    }

    return EncodePcmWav(samples);
}

}  // namespace blockheads
