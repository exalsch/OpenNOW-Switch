#pragma once

#include <cstdint>
#include <optional>
#include <utility>

namespace opennow::webrtc
{

class DecodeRecoveryState
{
public:
    using Generation = uint64_t;

    enum class Completion
    {
        Accepted,
        Stale,
        Failed,
    };

    void require_resync()
    {
        ++generation_;
        waiting_for_idr_ = true;
        reset_pending_ = true;
        keyframe_pending_ = true;
    }

    // Returns true when a new resync starts and the queued units are stale.
    bool report_damage()
    {
        if (waiting_for_idr_) {
            // The damaged unit can be the requested keyframe. Without a second
            // request the picture stays frozen until the stall timeout.
            keyframe_pending_ = true;
            return false;
        }
        require_resync();
        return true;
    }

    std::optional<Generation> admit(bool idr)
    {
        if (waiting_for_idr_) {
            if (!idr)
                return std::nullopt;
            waiting_for_idr_ = false;
            keyframe_pending_ = false;
        }
        return generation_;
    }

    bool is_current(Generation generation) const
    {
        return generation == generation_;
    }

    Completion complete(Generation generation, bool success)
    {
        if (!is_current(generation))
            return Completion::Stale;
        if (!success) {
            require_resync();
            return Completion::Failed;
        }
        return Completion::Accepted;
    }

    bool waiting_for_idr() const
    {
        return waiting_for_idr_;
    }

    bool take_decoder_reset()
    {
        return std::exchange(reset_pending_, false);
    }

    bool take_keyframe_request()
    {
        return std::exchange(keyframe_pending_, false);
    }

    void defer_keyframe_request()
    {
        if (waiting_for_idr())
            keyframe_pending_ = true;
    }

private:
    Generation generation_ = 0;
    bool waiting_for_idr_ = false;
    bool reset_pending_ = false;
    bool keyframe_pending_ = false;
};

}
