#include "audio_playback.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

namespace blockheads {

void AudioPlayback::PlayQueued(AudioEngine& engine) {
    const std::vector<QueuedSound> queued = engine.ConsumeQueue();
    if (queued.empty() || engine.IsMuted()) {
        return;
    }
#ifdef _WIN32
    const QueuedSound& last = queued.back();
    active_buffer_ =
        AudioEngine::BuildWavBuffer(last.event, last.variant, engine.Volume());
    if (!active_buffer_.empty()) {
        PlaySoundA(reinterpret_cast<LPCSTR>(active_buffer_.data()),
                   nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
#else
    (void)queued;
#endif
}

}  // namespace blockheads
