#pragma once

#include <borealis.hpp>
#include <borealis/views/h_scrolling_frame.hpp>

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace opennow
{

struct LibraryViewChip
{
    std::string id;
    std::string name;
    std::size_t count = 0;
};

// One chip per library view and a chip that creates a collection. The active
// chip is always visible while no chip has the focus.
class LibraryViewStrip final : public brls::HScrollingFrame
{
  public:
    LibraryViewStrip(std::function<void(const std::string&)> selected, std::function<void()> create);

    // Keeps the chips and changes their content, so a chip survives a change
    // that it started itself.
    void Update(const std::vector<LibraryViewChip>& views, const std::string& active);
    std::vector<brls::View*> Chips() const;
    brls::View* ActiveChip() const;

    void draw(NVGcontext* vg, float x, float y, float width, float height,
              brls::Style style, brls::FrameContext* ctx) override;
    void onChildFocusGained(brls::View* directChild, brls::View* focusedView) override;
    void onChildFocusLost(brls::View* directChild, brls::View* focusedView) override;

  private:
    class Chip;

    std::function<void(const std::string&)> selected_;
    brls::Box* content_ = nullptr;
    std::vector<Chip*> chips_;
    Chip* new_chip_ = nullptr;
    Chip* active_chip_ = nullptr;
    bool chip_focused_ = false;
    bool reveal_active_ = false;
};

} // namespace opennow
