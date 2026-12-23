#include "webrtc/decode_recovery_state.hpp"
#include "webrtc/keyframe_request_policy.hpp"

#include <cassert>
#include <chrono>

namespace
{

using namespace std::chrono_literals;

struct Recovery
{
    std::chrono::milliseconds frozen {};
    int requests = 0;
};

// Runs the poll loop at 60 Hz after one lost packet. The server ignores the
// first requests and answers a later one. No other packet is lost, so no damage
// report asks for a keyframe again.
Recovery recover_after_ignored_requests(int ignored, int measured_rtt_ms,
                                        std::chrono::milliseconds answer_time)
{
    opennow::webrtc::DecodeRecoveryState state;
    opennow::webrtc::KeyframeRequestLimiter limiter;
    const std::chrono::steady_clock::time_point damage {10s};
    std::chrono::milliseconds answer_at = 0ms;
    Recovery result;

    assert(limiter.TryAcquire(damage - 900ms)); // request at the stream start
    assert(state.admit(true));
    assert(state.report_damage());
    for (; result.frozen < 10s; result.frozen += 16ms) {
        if (state.admit(answer_at != 0ms && result.frozen >= answer_at))
            break;
        const auto now = damage + result.frozen;
        if (!state.take_keyframe_request() && !limiter.AnswerOverdue(now, measured_rtt_ms))
            continue;
        if (!limiter.TryAcquire(now)) {
            state.defer_keyframe_request();
            continue;
        }
        if (++result.requests > ignored && answer_at == 0ms)
            answer_at = result.frozen + answer_time;
    }
    return result;
}

void test_unanswered_request_is_repeated()
{
    const auto answered = recover_after_ignored_requests(0, 20, 48ms);
    assert(answered.requests == 1 && answered.frozen <= 64ms);

    const auto ignored = recover_after_ignored_requests(1, 20, 48ms);
    assert(ignored.requests == 2 && ignored.frozen <= 330ms);

    // Recorded stream start: the first round trip samples are far too high.
    const auto recorded = recover_after_ignored_requests(1, 137, 48ms);
    assert(recorded.requests == 2 && recorded.frozen <= 450ms);

    // The request at the stream start used a part of the burst, so the limiter
    // holds the third request until 600 ms.
    const auto ignored_twice = recover_after_ignored_requests(2, 20, 48ms);
    assert(ignored_twice.requests == 3 && ignored_twice.frozen <= 700ms);

    // A slow answer is not a missing answer.
    const auto slow = recover_after_ignored_requests(0, 300, 350ms);
    assert(slow.requests == 1);
}

}

int main()
{
    test_unanswered_request_is_repeated();

    using State = opennow::webrtc::DecodeRecoveryState;
    using Completion = State::Completion;

    State state;
    assert(state.admit(false));
    assert(!state.take_decoder_reset());
    assert(!state.take_keyframe_request());

    state.require_resync();
    assert(state.waiting_for_idr());
    assert(!state.admit(false));
    assert(state.take_keyframe_request());
    assert(!state.take_keyframe_request());
    state.defer_keyframe_request();
    assert(state.take_keyframe_request());

    const auto old_idr = state.admit(true);
    assert(old_idr);
    assert(!state.waiting_for_idr());
    assert(state.admit(false) == old_idr);
    state.defer_keyframe_request();
    assert(!state.take_keyframe_request());
    assert(state.take_decoder_reset());
    assert(!state.take_decoder_reset());

    state.require_resync();
    assert(!state.is_current(*old_idr));
    assert(state.complete(*old_idr, true) == Completion::Stale);
    assert(state.waiting_for_idr());
    assert(!state.admit(false));
    assert(state.take_keyframe_request());
    assert(state.take_decoder_reset());

    const auto new_idr = state.admit(true);
    assert(new_idr && new_idr != old_idr);
    assert(state.admit(false) == new_idr);
    assert(state.complete(*old_idr, false) == Completion::Stale);
    assert(state.is_current(*new_idr));
    assert(!state.take_decoder_reset());
    assert(!state.take_keyframe_request());
    assert(state.complete(*new_idr, true) == Completion::Accepted);
    assert(state.admit(false) == new_idr);

    assert(state.complete(*new_idr, false) == Completion::Failed);
    assert(!state.is_current(*new_idr));
    assert(state.waiting_for_idr());
    assert(!state.admit(false));
    assert(state.take_decoder_reset());
    assert(state.take_keyframe_request());
    assert(state.complete(*new_idr, true) == Completion::Stale);
    assert(state.waiting_for_idr());

    const auto retry = state.admit(true);
    assert(retry && retry != new_idr);
    assert(state.admit(false) == retry);
    assert(state.complete(*retry, false) == Completion::Failed);
    assert(!state.admit(false));
    assert(state.take_keyframe_request());

    // Damage in a running stream starts a resync. Damage while the stream waits
    // for a keyframe can be the keyframe itself: ask again, keep the generation.
    State damaged;
    const auto running = damaged.admit(false);
    assert(running && damaged.report_damage());
    assert(damaged.waiting_for_idr() && !damaged.is_current(*running));
    assert(damaged.take_keyframe_request());
    assert(damaged.take_decoder_reset());
    assert(!damaged.report_damage());
    assert(damaged.waiting_for_idr());
    assert(damaged.take_keyframe_request());
    assert(!damaged.take_decoder_reset());

    // An intact keyframe after the damage makes the second request unnecessary.
    assert(!damaged.report_damage());
    assert(damaged.admit(true));
    assert(!damaged.take_keyframe_request());
}
