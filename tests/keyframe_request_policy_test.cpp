#include "webrtc/keyframe_request_policy.hpp"

#include <cassert>
#include <chrono>

int main()
{
    using namespace std::chrono_literals;
    using opennow::webrtc::KeyframeRequestLimiter;
    const std::chrono::steady_clock::time_point start {10s};

    // The first request is never delayed. A retry for a damaged keyframe waits
    // long enough for the answer to the first request.
    {
        KeyframeRequestLimiter limiter;
        assert(limiter.TryAcquire(start));
        assert(!limiter.TryAcquire(start));
        assert(!limiter.TryAcquire(start + 249ms));
        assert(limiter.TryAcquire(start + 250ms));
        assert(!limiter.TryAcquire(start + 499ms));
        assert(limiter.TryAcquire(start + 500ms));
    }

    // After a burst of three the rate is one request per 1.5 s.
    {
        KeyframeRequestLimiter limiter;
        assert(limiter.TryAcquire(start));
        assert(limiter.TryAcquire(start + 250ms));
        assert(limiter.TryAcquire(start + 500ms));
        assert(!limiter.TryAcquire(start + 750ms));
        assert(!limiter.TryAcquire(start + 1499ms));
        assert(limiter.TryAcquire(start + 1500ms));
        assert(!limiter.TryAcquire(start + 1750ms));
        assert(limiter.TryAcquire(start + 3000ms));
    }

    // A stream that asks all the time gets no more than the burst on top of the
    // sustained rate, so keyframes cannot feed a loss loop.
    {
        KeyframeRequestLimiter limiter;
        int granted = 0;
        for (auto elapsed = 0ms; elapsed < 60s; elapsed += 16ms)
            granted += limiter.TryAcquire(start + elapsed) ? 1 : 0;
        assert(granted >= 40 && granted <= 43);
    }

    // A quiet period restores the burst, but not more than the burst.
    {
        KeyframeRequestLimiter limiter;
        for (auto elapsed = 0ms; elapsed <= 500ms; elapsed += 250ms)
            assert(limiter.TryAcquire(start + elapsed));
        const auto later = start + 1h;
        assert(limiter.TryAcquire(later));
        assert(limiter.TryAcquire(later + 250ms));
        assert(limiter.TryAcquire(later + 500ms));
        assert(!limiter.TryAcquire(later + 750ms));
    }

    // Silence after a request is only a lost answer when the answer had enough
    // time to arrive. A repetition on a slow link would otherwise overtake it.
    {
        KeyframeRequestLimiter limiter;
        assert(!limiter.AnswerOverdue(start, 20));
        assert(limiter.TryAcquire(start));
        assert(!limiter.AnswerOverdue(start + 249ms, 20));
        assert(limiter.AnswerOverdue(start + 250ms, 20));
        assert(!limiter.AnswerOverdue(start + 699ms, 300));
        assert(limiter.AnswerOverdue(start + 700ms, 300));
        // Unknown round trip time
        assert(!limiter.AnswerOverdue(start + 499ms, -1));
        assert(limiter.AnswerOverdue(start + 500ms, -1));

        assert(limiter.TryAcquire(start + 250ms));
        assert(!limiter.AnswerOverdue(start + 499ms, 20));
        assert(limiter.AnswerOverdue(start + 500ms, 20));
    }
    return 0;
}
