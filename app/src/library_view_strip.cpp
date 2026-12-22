#include "library_view_strip.hpp"

#include "localization.hpp"
#include "ui_theme.hpp"

#include <borealis/core/touch/tap_gesture.hpp>

#include <algorithm>
#include <utility>

namespace opennow
{
namespace
{

constexpr float kStripHeight = 36;
constexpr float kChipHeight = 30;
constexpr float kMaxNameWidth = 400;

void SetCaption(brls::Label* label, const std::string& text, float font_size)
{
    label->setText(text);
    label->setWidth(std::min(ui::TextWidth(text, font_size, ui::FontRole::Medium) + 4, kMaxNameWidth));
}

} // namespace

class LibraryViewStrip::Chip final : public brls::Box
{
  public:
    explicit Chip(std::function<void(const std::string&)> activate)
        : brls::Box(brls::Axis::ROW)
    {
        setHeight(kChipHeight);
        setShrink(0);
        setPadding(0, 10, 0, 10);
        setMarginRight(8);
        setAlignItems(brls::AlignItems::CENTER);
        setCornerRadius(kChipHeight / 2);
        setBorderThickness(1);
        setFocusable(true);
        setHideHighlightBackground(true);
        setHighlightPadding(2);
        setHighlightCornerRadius(kChipHeight / 2 + 2);
        name_ = ui::MakeLabel({}, 14, ui::Text(), ui::FontRole::Medium);
        name_->setSingleLine(true);
        name_->setShrink(0);
        addView(name_);
        count_ = ui::MakeLabel({}, 12, ui::Muted(), ui::FontRole::Medium);
        count_->setSingleLine(true);
        count_->setShrink(0);
        count_->setMarginLeft(4);
        addView(count_);
        registerClickAction([this, activate = std::move(activate)](brls::View*) {
            activate(view_id_);
            return true;
        });
        addGestureRecognizer(new brls::TapGestureRecognizer(this));
        UpdateChrome(false);
    }

    void Set(const std::string& view_id, const std::string& name, const std::string& count, bool active)
    {
        view_id_ = view_id;
        active_ = active;
        setId("library-view-" + view_id);
        SetCaption(name_, name, 14);
        SetCaption(count_, count, 12);
        count_->setVisibility(count.empty() ? brls::Visibility::GONE : brls::Visibility::VISIBLE);
        updateActionHint(brls::BUTTON_A, Tr("Choose"));
        UpdateChrome(brls::Application::getCurrentFocus() == this);
    }

    void onFocusGained() override
    {
        brls::Box::onFocusGained();
        UpdateChrome(true);
    }

    void onFocusLost() override
    {
        brls::Box::onFocusLost();
        UpdateChrome(false);
    }

  private:
    void UpdateChrome(bool focused)
    {
        setBackgroundColor(active_ ? nvgRGB(24, 38, 22) : ui::Ground());
        setBorderColor(active_ || focused ? ui::Green() : ui::Rule());
        name_->setTextColor(active_ || focused ? ui::Text() : ui::Muted());
    }

    std::string view_id_;
    brls::Label* name_ = nullptr;
    brls::Label* count_ = nullptr;
    bool active_ = false;
};

LibraryViewStrip::LibraryViewStrip(
    std::function<void(const std::string&)> selected, std::function<void()> create)
    : selected_(std::move(selected))
{
    setId("library-views");
    setHeight(kStripHeight);
    setShrink(0);
    setScrollingIndicatorVisible(false);
    // The hidden indicator is the only child so far. Without layout it cannot
    // overlap the chips.
    getChildren().front()->setVisibility(brls::Visibility::GONE);
    setScrollingBehavior(brls::ScrollingBehavior::CENTERED);
    content_ = new brls::Box(brls::Axis::ROW);
    content_->setPadding(0, 4, 0, 4);
    content_->setAlignItems(brls::AlignItems::CENTER);
    new_chip_ = new Chip([create = std::move(create)](const std::string&) { create(); });
    new_chip_->setMarginRight(0);
    content_->addView(new_chip_);
    setContentView(content_);
}

void LibraryViewStrip::Update(const std::vector<LibraryViewChip>& views, const std::string& active)
{
    while (chips_.size() < views.size())
    {
        auto* chip = new Chip(selected_);
        content_->addView(chip, chips_.size());
        chips_.push_back(chip);
    }
    // The chip that creates a collection stays, so it can take the focus of a
    // chip that goes away.
    while (chips_.size() > views.size())
    {
        Chip* chip = chips_.back();
        chips_.pop_back();
        if (active_chip_ == chip)
            active_chip_ = nullptr;
        if (brls::Application::getCurrentFocus() == chip)
            brls::Application::giveFocus(new_chip_);
        content_->setLastFocusedView(new_chip_);
        content_->removeView(chip);
    }

    active_chip_ = nullptr;
    for (std::size_t index = 0; index < views.size(); ++index)
    {
        const auto& view = views[index];
        chips_[index]->Set(view.id, view.name, std::to_string(view.count), view.id == active);
        if (view.id == active)
            active_chip_ = chips_[index];
    }
    new_chip_->Set("new", "+ " + Tr("New collection"), {}, false);
    if (!chip_focused_)
        content_->setLastFocusedView(ActiveChip());
    reveal_active_ = true;
}

std::vector<brls::View*> LibraryViewStrip::Chips() const
{
    std::vector<brls::View*> views(chips_.begin(), chips_.end());
    views.push_back(new_chip_);
    return views;
}

brls::View* LibraryViewStrip::ActiveChip() const
{
    return active_chip_ ? active_chip_ : new_chip_;
}

void LibraryViewStrip::draw(NVGcontext* vg, float x, float y, float width, float height,
                            brls::Style style, brls::FrameContext* ctx)
{
    if (reveal_active_ && !chip_focused_ && active_chip_)
    {
        reveal_active_ = false;
        const float middle = active_chip_->getFrame().getMidX() - content_->getFrame().getMinX();
        const float limit = std::max(0.0f, content_->getWidth() - getWidth());
        setContentOffsetX(std::clamp(middle - getWidth() / 2, 0.0f, limit), false);
    }
    brls::HScrollingFrame::draw(vg, x, y, width, height, style, ctx);
}

void LibraryViewStrip::onChildFocusGained(brls::View* directChild, brls::View* focusedView)
{
    chip_focused_ = true;
    brls::HScrollingFrame::onChildFocusGained(directChild, focusedView);
}

void LibraryViewStrip::onChildFocusLost(brls::View* directChild, brls::View* focusedView)
{
    chip_focused_ = false;
    reveal_active_ = true;
    brls::HScrollingFrame::onChildFocusLost(directChild, focusedView);
}

} // namespace opennow
