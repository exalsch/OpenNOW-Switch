#include "../app/src/stream/ffmpeg/VideoFrameTiming.hpp"

#include <cassert>

int main()
{
    using namespace opennow::video;

    assert(DecideFrame(90000, false, 0, true, 90000) == FrameDecision::Present);
    assert(DecideFrame(91500, false, 0, true, 90000) == FrameDecision::HoldPrevious);
    assert(DecideFrame(90000, true, 90600, true, 90000) == FrameDecision::DropSuperseded);
    assert(DecideFrame(90000, true, 91500, true, 90000) == FrameDecision::Present);
    assert(DecideFrame(91500, false, 0, false, 90000) == FrameDecision::Present);

    // A frame just past half a display period is shown, not held: the media
    // clock moves by a few milliseconds and would otherwise flip the decision.
    assert(DecideFrame(91000, false, 0, true, 90000) == FrameDecision::Present);
    assert(DecideFrame(91200, false, 0, true, 90000) == FrameDecision::HoldPrevious);
    // The later hold limit must not make a frame count as superseded earlier.
    assert(DecideFrame(89500, true, 91000, true, 90000) == FrameDecision::Present);

    // 60 fps on a 60 Hz display, each frame exactly at the half-period limit and
    // a clock that is alternately 2 ms early and 2 ms late: no repeat, no drop.
    for (uint32_t frame = 1; frame <= 60; ++frame) {
        const uint32_t timestamp = 90000 + frame * 1500;
        const uint32_t target = timestamp - 750 + (frame % 2 == 0 ? 180 : -180);
        assert(DecideFrame(timestamp, true, timestamp + 1500, true, target) ==
               FrameDecision::Present);
    }

    // RTP wraparound must retain signed timestamp ordering.
    assert(RtpDelta(0x00000100u, 0xfffffff0u) > 0);
    assert(RtpDelta(0xfffffff0u, 0x00000100u) < 0);
    return 0;
}
