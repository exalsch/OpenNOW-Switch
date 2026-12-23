#pragma once

#include "controller_assignment_policy.hpp"
#include "stream_overlay_policy.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace opennow::input
{

struct ControllerChordButtons
{
    bool minus         = false;
    bool plus          = false;
    bool y             = false;
    bool left_trigger  = false;
    bool right_trigger = false;
};

struct ControllerChords
{
    bool toggle_overlay = false;
    bool preempt_input  = false;
    bool open_keyboard  = false;
    bool exit_stream    = false;
};

// Finds the button combinations that control the stream view. The buttons of one
// combination must come from one controller: with two players, one player who
// holds ZL and ZR must not leave the stream when the other player presses Minus.
class ControllerChordDetector
{
  public:
    ControllerChords Update(
        const std::array<ControllerChordButtons, kRemoteControllerCount>& controllers,
        std::int64_t now_ms)
    {
        ControllerChords chords;
        for (std::size_t controller = 0; controller < controllers.size(); ++controller)
        {
            const auto& buttons = controllers[controller];
            const auto overlay = EvaluateOverlayChord(
                buttons.minus, buttons.plus, overlay_[controller], now_ms);
            overlay_[controller] = overlay.next_state;
            chords.toggle_overlay |= overlay.toggle_overlay;
            chords.preempt_input |= overlay.preempt_input;
            chords.open_keyboard |= buttons.minus && buttons.y;
            chords.exit_stream |=
                buttons.left_trigger && buttons.right_trigger && buttons.minus;
        }
        return chords;
    }

  private:
    std::array<OverlayChordState, kRemoteControllerCount> overlay_ {};
};

} // namespace opennow::input
