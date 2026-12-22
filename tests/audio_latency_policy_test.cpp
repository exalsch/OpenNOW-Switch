#include "stream/audio/AudioLatencyPolicy.hpp"

#include <cassert>

static_assert(opennow::audio::ClampTargetBufferMs(5) == 30);
static_assert(opennow::audio::ClampTargetBufferMs(140) == 100);
static_assert(opennow::audio::PrimePacketCount(40) == 4);
static_assert(opennow::audio::InitialJitterHoldUs(40) == 40000);
static_assert(opennow::audio::ResyncJitterHoldUs(40) == 30000);
static_assert(opennow::audio::PacketReorderGraceUs() == 4000);
static_assert(opennow::audio::EstimatePlayedSamples(480, 100000, 105000, 960, 48000) == 720);
static_assert(opennow::audio::EstimatePlayedSamples(480, 100000, 120000, 700, 48000) == 700);

// Buffers of 480 samples (10 ms) at 48 kHz. Playback goes on between releases.
static_assert(opennow::audio::TrackPlayedSamples(480, 100000, 105000, 480, 960, 48000) == 720);
// It cannot pass the end of a buffer that the device has not released.
static_assert(opennow::audio::TrackPlayedSamples(480, 100000, 130000, 480, 960, 48000) == 960);
// A release proves a position, also when the estimate is behind it.
static_assert(opennow::audio::TrackPlayedSamples(500, 100000, 101000, 960, 1440, 48000) == 960);
// A release that is noticed late must not move the clock back.
static_assert(opennow::audio::TrackPlayedSamples(960, 100000, 103000, 960, 1440, 48000) == 1104);

int main()
{
    assert(opennow::audio::InitialJitterHoldUs(30) <
           opennow::audio::InitialJitterHoldUs(100));
    assert(opennow::audio::ResyncJitterHoldUs(100) == 50000);
    assert(opennow::audio::EstimatePlayedSamples(100, 0, 200000, 90, 48000) == 90);
    return 0;
}
