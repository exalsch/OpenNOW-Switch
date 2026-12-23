#pragma once

#include <cstddef>
#include <cstdint>

namespace opennow::video {

enum class FrameDecision {
    Present,
    HoldPrevious,
    DropSuperseded,
};

struct FrameTimingPolicy {
    // Half of a 60 Hz frame. This tolerates scheduling quantization without
    // presenting a full frame ahead of the audio-derived media clock.
    int32_t maximum_early_ticks = 750;
    // A frame is held only when it is a further 4 ms early. With one shared limit
    // a frame close to it is held and then dropped each time the media clock or
    // the display timing moves by a few milliseconds.
    int32_t hold_hysteresis_ticks = 360;
};

inline int32_t RtpDelta(uint32_t timestamp, uint32_t target)
{
    return static_cast<int32_t>(timestamp - target);
}

inline FrameDecision DecideFrame(uint32_t front_timestamp,
                                 bool has_next,
                                 uint32_t next_timestamp,
                                 bool has_previous,
                                 uint32_t target_timestamp,
                                 const FrameTimingPolicy& policy = {})
{
    if (has_previous && RtpDelta(front_timestamp, target_timestamp) >
                            policy.maximum_early_ticks + policy.hold_hysteresis_ticks)
        return FrameDecision::HoldPrevious;

    // If another frame is already due, the front frame missed its display
    // opportunity. Presenting it would add latency and create a catch-up burst.
    if (has_next && RtpDelta(next_timestamp, target_timestamp) <= policy.maximum_early_ticks)
        return FrameDecision::DropSuperseded;

    return FrameDecision::Present;
}

// Frame selection while no media clock exists, for example because the server
// sends no RTCP sender reports for audio. Network and decoder jitter move frames
// across the display refresh: one refresh gets no frame and the next one gets
// two. Dropping the older one then shows a repeat and a skip each time. One
// frame may wait instead, so that it fills the next gap.
class UnclockedFrameBacklog
{
public:
    // Call once per display refresh with the number of queued frames. Returns
    // how many of the oldest frames to drop before the next one is presented.
    std::size_t FramesToDrop(std::size_t waiting)
    {
        if (waiting <= 1) {
            surplus_refreshes_ = 0;
            return 0;
        }

        std::size_t drop = waiting - kMaximumFramesPerRefresh;
        if (++surplus_refreshes_ >= kMaximumSurplusRefreshes) {
            // No refresh needed the waiting frame, so it only adds latency.
            surplus_refreshes_ = 0;
            ++drop;
        }
        return drop;
    }

    void Reset() { surplus_refreshes_ = 0; }

private:
    // The frame to present and one that waits.
    static constexpr std::size_t kMaximumFramesPerRefresh = 2;
    // Two seconds at 60 Hz.
    static constexpr int kMaximumSurplusRefreshes = 120;

    int surplus_refreshes_ = 0;
};

} // namespace opennow::video
