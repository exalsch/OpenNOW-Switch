#pragma once

#include <algorithm>
#include <chrono>

namespace opennow::webrtc
{

// Limits keyframe requests. A keyframe that is itself damaged needs a second
// request soon, because the picture stays frozen until an intact one arrives.
// Large keyframes also cause packet bursts, so the sustained rate stays at one
// request per 1.5 s and only a short burst is faster than that.
class KeyframeRequestLimiter
{
  public:
    using TimePoint = std::chrono::steady_clock::time_point;

    bool TryAcquire(TimePoint now)
    {
        if (!requested_)
        {
            requested_    = true;
            credit_       = kRefill * (kBurst - 1);
            last_request_ = now;
            last_refill_  = now;
            return true;
        }

        credit_      = std::min(kRefill * kBurst, credit_ + (now - last_refill_));
        last_refill_ = now;
        if (now - last_request_ < kMinimumGap || credit_ < kRefill)
            return false;
        credit_ -= kRefill;
        last_request_ = now;
        return true;
    }

  private:
    using Duration = std::chrono::steady_clock::duration;

    // Longer than a round trip plus the encoder delay of an intact answer.
    static constexpr Duration kMinimumGap = std::chrono::milliseconds(250);
    static constexpr Duration kRefill     = std::chrono::milliseconds(1500);
    static constexpr int kBurst           = 3;

    bool requested_ = false;
    Duration credit_ {};
    TimePoint last_request_ {};
    TimePoint last_refill_ {};
};

} // namespace opennow::webrtc
