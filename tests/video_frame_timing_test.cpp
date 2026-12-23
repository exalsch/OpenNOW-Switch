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

    // Without a media clock one frame may wait, older ones are dropped.
    {
        UnclockedFrameBacklog backlog;
        assert(backlog.FramesToDrop(0) == 0);
        assert(backlog.FramesToDrop(1) == 0);
        assert(backlog.FramesToDrop(2) == 0);
        assert(backlog.FramesToDrop(3) == 1);
        assert(backlog.FramesToDrop(4) == 2);
    }
    // Frames that arrive around the display refresh come as none, then two. The
    // waiting frame fills the gap: one repeat at the start, then no repeat, no drop.
    {
        UnclockedFrameBacklog backlog;
        std::size_t waiting = 0;
        int repeats = 0;
        for (int draw = 0; draw < 600; ++draw)
        {
            waiting += draw % 2 == 0 ? 0 : 2;
            assert(backlog.FramesToDrop(waiting) == 0);
            if (waiting == 0)
                ++repeats;
            else
                --waiting;
        }
        assert(repeats == 1);
    }
    // A frame that waits for two seconds only adds latency: drop one, then keep
    // the latency low without another drop.
    {
        UnclockedFrameBacklog backlog;
        std::size_t waiting = 1;
        std::size_t dropped = 0;
        for (int draw = 1; draw <= 600; ++draw)
        {
            ++waiting;
            const std::size_t drop = backlog.FramesToDrop(waiting);
            assert(drop == (draw == 120 ? 1u : 0u));
            dropped += drop;
            waiting -= drop + 1;
        }
        assert(dropped == 1 && waiting == 0);
    }

    // RTP wraparound must retain signed timestamp ordering.
    assert(RtpDelta(0x00000100u, 0xfffffff0u) > 0);
    assert(RtpDelta(0xfffffff0u, 0x00000100u) < 0);
    return 0;
}
