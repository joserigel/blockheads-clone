#ifndef BLOCKHEADS_SRC_AUDIO_PLAYBACK_HPP_
#define BLOCKHEADS_SRC_AUDIO_PLAYBACK_HPP_

#include "audio.hpp"

#include <cstdint>
#include <vector>

namespace blockheads {

class AudioPlayback {
public:
    void PlayQueued(AudioEngine& engine);

private:
    std::vector<std::uint8_t> active_buffer_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_AUDIO_PLAYBACK_HPP_
