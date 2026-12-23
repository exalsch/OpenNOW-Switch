#include "controller_chord_policy.hpp"

#include <cassert>

int main()
{
    using namespace opennow::input;
    using Buttons = std::array<ControllerChordButtons, kRemoteControllerCount>;

    // One player: the same result as the overlay chord rule has without the detector.
    {
        ControllerChordDetector detector;
        Buttons buttons {};
        auto chords = detector.Update(buttons, 0);
        assert(!chords.toggle_overlay && !chords.preempt_input);
        assert(!chords.open_keyboard && !chords.exit_stream);

        buttons[0].minus = true;
        chords = detector.Update(buttons, 1000);
        assert(!chords.toggle_overlay && chords.preempt_input);
        buttons[0].plus = true;
        chords = detector.Update(buttons, 1050);
        assert(chords.toggle_overlay && chords.preempt_input);
        assert(!chords.open_keyboard && !chords.exit_stream);
    }

    // A combination counts only when one player presses all of its buttons.
    {
        ControllerChordDetector detector;
        Buttons buttons {};
        buttons[0].left_trigger = true;
        buttons[0].right_trigger = true;
        buttons[1].minus = true;
        assert(!detector.Update(buttons, 0).exit_stream);
        buttons[0].minus = true;
        assert(detector.Update(buttons, 16).exit_stream);
    }
    {
        ControllerChordDetector detector;
        Buttons buttons {};
        buttons[0].minus = true;
        buttons[1].y = true;
        assert(!detector.Update(buttons, 0).open_keyboard);
        buttons[1].minus = true;
        assert(detector.Update(buttons, 16).open_keyboard);
    }
    {
        ControllerChordDetector detector;
        Buttons buttons {};
        buttons[0].minus = true;
        buttons[1].plus = true;
        auto chords = detector.Update(buttons, 0);
        assert(!chords.toggle_overlay && chords.preempt_input);
        chords = detector.Update(buttons, 120);
        assert(!chords.toggle_overlay && !chords.preempt_input);
    }

    // Every player can open the overlay, also while another player holds a half.
    for (std::size_t player = 0; player < kRemoteControllerCount; ++player)
    {
        ControllerChordDetector detector;
        Buttons buttons {};
        const std::size_t other = (player + 1) % kRemoteControllerCount;
        buttons[other].plus = true;
        detector.Update(buttons, 0);
        assert(!detector.Update(buttons, 500).preempt_input);
        buttons[player].minus = true;
        buttons[player].plus = true;
        assert(detector.Update(buttons, 516).toggle_overlay);
    }
    return 0;
}
