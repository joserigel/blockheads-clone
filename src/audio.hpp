#ifndef BLOCKHEADS_SRC_AUDIO_HPP_
#define BLOCKHEADS_SRC_AUDIO_HPP_

#include <cstdint>
#include <vector>

namespace blockheads {

enum class SoundEvent : std::uint8_t {
    kMineHit = 0,
    kChopWood,
    kPlaceBlock,
    kCraftComplete,
    kWaterSplash,
    kCoinChime,
    kDeathWarning,
    kCreatureTame,
    kPianoPhrase,
};

struct QueuedSound {
    SoundEvent event = SoundEvent::kMineHit;
    int variant = 0;
};

class AudioEngine {
public:
    void SetMuted(bool muted) noexcept;
    bool IsMuted() const noexcept;

    void SetVolume(float volume_0_to_1) noexcept;
    float Volume() const noexcept;

    void Trigger(SoundEvent event, int variant = 0);
    void Update(float dt, bool is_underground, bool any_dying);

    std::vector<QueuedSound> ConsumeQueue();
    int TotalTriggeredCount() const noexcept;
    int PianoPhrasesTriggered() const noexcept;

    static std::vector<std::uint8_t> BuildWavBuffer(SoundEvent event,
                                                    int variant = 0,
                                                    float volume = 0.65F);

private:
    bool muted_ = false;
    float volume_ = 0.65F;
    float piano_timer_ = 12.0F;
    float warning_timer_ = 0.0F;
    int next_piano_phrase_ = 0;
    int total_triggered_ = 0;
    int piano_triggered_ = 0;
    std::vector<QueuedSound> pending_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_AUDIO_HPP_
