#include "library_menus.hpp"

#include "app_state.hpp"
#include "library_view_policy.hpp"
#include "localization.hpp"
#include "ui_action_guard.hpp"
#include "ui_theme.hpp"

#include <borealis.hpp>

#include <algorithm>
#include <utility>
#include <vector>

namespace opennow::library
{
namespace
{

constexpr const char* kCheckMark = "\uE5CA"; // Material Icons "check"
constexpr float kMenuWidth = 600;
constexpr float kRowHeight = 50;
constexpr float kRowGap = 6;
constexpr float kMaxListHeight = 400;

// Only the UI thread reads and changes it.
std::uint64_t change_revision = 0;

bool IsLive(const MenuContext& context)
{
    const auto& state = AppState::Instance();
    return context.alive && context.alive->load() && !context.user_id.empty() &&
        state.IsCurrentSession(context.session_generation) &&
        state.session()->user.user_id == context.user_id;
}

// Loads the present data, changes it and saves it. The caller sees the change
// only after a successful save, so a failed save leaves nothing to revert.
bool ChangeLibrary(const MenuContext& context, const std::function<bool(UserLibrary&)>& change)
{
    if (!IsLive(context))
        return false;
    const std::string path = CollectionsPath();
    UserLibrary value = LoadUserLibrary(path, context.user_id);
    if (!change(value))
        return false;
    if (!SaveUserLibrary(path, context.user_id, value))
    {
        brls::Application::notify(Tr("Favorites and collections could not be saved. Check the SD card."));
        return false;
    }
    ++change_revision;
    if (context.changed)
        context.changed(value);
    return true;
}

std::string ErrorText(NameError error)
{
    switch (error)
    {
        case NameError::Empty:
        case NameError::TooLong: return Tr("Enter a name with 1 to 24 characters.");
        case NameError::Duplicate: return Tr("A collection with this name already exists.");
        case NameError::LimitReached: return Tr("You can create at most 32 collections.");
        case NameError::None: break;
    }
    return {};
}

bool NotifyNameError(NameError error)
{
    if (error == NameError::None)
        return false;
    brls::Application::notify(ErrorText(error));
    return true;
}

// Asks for a name and creates the collection. A game id puts the game into it,
// otherwise the new collection becomes the active view.
void AskNewCollection(const MenuContext& context, const std::string& game_id,
                      std::function<void(const Collection&)> created = {})
{
    if (!IsLive(context))
        return;
    const UserLibrary present = LoadUserLibrary(CollectionsPath(), context.user_id);
    if (ValidateName(present, {}) == NameError::LimitReached)
    {
        NotifyNameError(NameError::LimitReached);
        return;
    }
    brls::Application::getImeManager()->openForText(
        [context, game_id, created = std::move(created)](std::string name) {
            NameError error = NameError::None;
            Collection collection;
            const bool saved = ChangeLibrary(context, [&](UserLibrary& library) {
                error = ValidateName(library, name);
                const std::string id = CreateCollection(library, name);
                if (id.empty())
                    return false;
                if (game_id.empty())
                    library.view.active = id;
                else
                    ToggleInCollection(library, id, game_id);
                collection = *FindCollection(library, id);
                return true;
            });
            if (NotifyNameError(error) || !saved)
                return;
            brls::Application::notify(Tr("Collection created"));
            if (created)
                created(collection);
        },
        Tr("New collection"), Tr("Enter a collection name"),
        static_cast<int>(kMaxNameCodePoints), "");
}

void AskRename(const MenuContext& context, const Collection& collection)
{
    if (!IsLive(context))
        return;
    brls::Application::getImeManager()->openForText(
        [context, id = collection.id](std::string name) {
            NameError error = NameError::None;
            const bool saved = ChangeLibrary(context, [&](UserLibrary& library) {
                error = ValidateName(library, name, id);
                return RenameCollection(library, id, name);
            });
            if (!NotifyNameError(error) && saved)
                brls::Application::notify(Tr("Collection renamed"));
        },
        Tr("Rename collection"), Tr("Enter a collection name"),
        static_cast<int>(kMaxNameCodePoints), collection.name);
}

void AskDelete(const MenuContext& context, const Collection& collection)
{
    if (!IsLive(context))
        return;
    auto* dialog = new brls::Dialog(
        TrFormat("Delete the collection \"{0}\"? Its games stay in your library.", {collection.name}));
    // Cancel has the focus, so a second press of A deletes nothing.
    dialog->addButton(Tr("Cancel"), [] {});
    dialog->addButton(Tr("Delete"), [context, id = collection.id] {
        if (ChangeLibrary(context, [&id](UserLibrary& library) { return DeleteCollection(library, id); }))
            brls::Application::notify(Tr("Collection deleted"));
    });
    dialog->setCancelable(true);
    dialog->open();
}

void RemoveFromCollection(const MenuContext& context, const Collection& collection,
                          const std::string& game_id)
{
    const bool saved = ChangeLibrary(context, [&](UserLibrary& library) {
        return InView(library, collection.id, game_id) &&
            !ToggleInCollection(library, collection.id, game_id);
    });
    if (saved)
        brls::Application::notify(TrFormat("Removed from {0}", {collection.name}));
}

// A list of actions above the page that opened it.
class MenuView final : public brls::Box
{
  public:
    MenuView(const std::string& id, const std::string& title)
        : brls::Box(brls::Axis::COLUMN)
    {
        setId(id);
        setBackgroundColor(nvgRGBA(0, 0, 0, 170));
        setAlignItems(brls::AlignItems::CENTER);
        setJustifyContent(brls::JustifyContent::CENTER);

        auto* panel = new brls::Box(brls::Axis::COLUMN);
        panel->setId("library-menu-panel");
        panel->setWidth(kMenuWidth);
        panel->setShrink(0);
        panel->setPadding(18, 20, 16, 20);
        panel->setCornerRadius(14);
        panel->setBorderThickness(1);
        panel->setBorderColor(ui::Rule());
        panel->setBackgroundColor(ui::Ground());
        auto* heading = ui::MakeLabel(title, 20, ui::Text(), ui::FontRole::Heading);
        heading->setId("library-menu-title");
        heading->setSingleLine(true);
        heading->setWidthPercentage(100);
        heading->setShrink(0);
        heading->setMarginBottom(10);
        panel->addView(heading);

        frame_ = new ui::FadingScrollFrame();
        frame_->setId("library-menu-list");
        frame_->setShrink(0);
        frame_->setScrollingIndicatorVisible(false);
        frame_->setScrollingBehavior(brls::ScrollingBehavior::CENTERED);
        list_ = new brls::Box(brls::Axis::COLUMN);
        list_->setPadding(4);
        frame_->setContentView(list_);
        panel->addView(frame_);
        addView(panel);

        registerAction(Tr("Back"), brls::BUTTON_B, [this](brls::View*) {
            Close();
            return true;
        });
    }

    ~MenuView() override { alive_->store(false); }

    bool isTranslucent() override { return true; }

    ui::ActionRow* Add(const std::string& id, const std::string& title, const std::string& value,
                       std::function<void(ui::ActionRow*)> action,
                       ui::ActionTone tone = ui::ActionTone::Neutral)
    {
        return Insert(list_->getChildren().size(), id, title, value, std::move(action), tone);
    }

    ui::ActionRow* Insert(std::size_t position, const std::string& id, const std::string& title,
                          const std::string& value, std::function<void(ui::ActionRow*)> action,
                          ui::ActionTone tone = ui::ActionTone::Neutral)
    {
        auto* row = new ui::ActionRow(title, value, [this, action = std::move(action)](brls::View* view) {
            auto* row = static_cast<ui::ActionRow*>(view);
            if (!closing_)
                RunUiAction("library.menu", [&action, row] { action(row); });
            return true;
        }, tone);
        row->setId(id);
        row->setHeight(kRowHeight);
        row->setMarginBottom(kRowGap);
        list_->addView(row, position);
        const float height = list_->getChildren().size() * (kRowHeight + kRowGap) + 8;
        frame_->setHeight(std::min(height, kMaxListHeight));
        return row;
    }

    // Adds an action that runs when the menu is gone and the page below has the
    // focus again.
    void AddClosing(const std::string& id, const std::string& title, const std::string& value,
                    std::function<void()> action, ui::ActionTone tone = ui::ActionTone::Neutral)
    {
        Add(id, title, value, [this, action = std::move(action)](ui::ActionRow*) { Close(action); }, tone);
    }

    void Close(std::function<void()> then = [] {})
    {
        if (closing_)
            return;
        closing_ = true;
        brls::Application::popActivity(brls::TransitionAnimation::FADE, std::move(then));
    }

    void Open() { brls::Application::pushActivity(new brls::Activity(this)); }

    std::shared_ptr<std::atomic_bool> alive() const { return alive_; }
    std::size_t RowCount() { return list_->getChildren().size(); }

  private:
    ui::FadingScrollFrame* frame_ = nullptr;
    brls::Box* list_ = nullptr;
    bool closing_ = false;
    std::shared_ptr<std::atomic_bool> alive_ = std::make_shared<std::atomic_bool>(true);
};

void InsertPickerRow(MenuView* menu, std::size_t position, const MenuContext& context,
                     const Collection& collection, const std::string& game_id, bool selected)
{
    menu->Insert(position, "library-pick-" + collection.id, collection.name, selected ? kCheckMark : "",
        [context, id = collection.id, game_id](ui::ActionRow* row) {
            bool now_selected = false;
            const bool saved = ChangeLibrary(context, [&](UserLibrary& library) {
                if (!FindCollection(library, id))
                    return false;
                now_selected = ToggleInCollection(library, id, game_id);
                return true;
            });
            if (saved)
                row->SetValue(now_selected ? kCheckMark : "");
        });
}

} // namespace

std::string CollectionNames(const UserLibrary& library, const std::string& game_id)
{
    std::string names;
    for (const Collection& collection : library.collections)
        if (InView(library, collection.id, game_id))
            names += (names.empty() ? "" : ", ") + collection.name;
    return names;
}

std::uint64_t ChangeRevision()
{
    return change_revision;
}

bool ToggleFavoriteAndSave(const MenuContext& context, const std::string& game_id)
{
    if (game_id.empty())
        return false;
    bool favorite = false;
    const bool saved = ChangeLibrary(context, [&](UserLibrary& library) {
        favorite = ToggleFavorite(library, game_id);
        return true;
    });
    if (saved)
        brls::Application::notify(Tr(favorite ? "Added to favorites" : "Removed from favorites"));
    return saved;
}

bool SaveViewPreferences(const MenuContext& context, const ViewPreferences& view)
{
    if (!IsLive(context))
        return false;
    const std::string path = CollectionsPath();
    UserLibrary value = LoadUserLibrary(path, context.user_id);
    value.view = view;
    return SaveUserLibrary(path, context.user_id, value);
}

void OpenNewCollection(MenuContext context)
{
    AskNewCollection(context, {});
}

void OpenCollectionPicker(MenuContext context, const std::string& game_id, const std::string& game_title)
{
    if (!IsLive(context) || game_id.empty())
        return;
    const UserLibrary library = LoadUserLibrary(CollectionsPath(), context.user_id);
    auto* menu = new MenuView("library-picker", Tr("Collections") + " · " + game_title);
    for (const Collection& collection : library.collections)
        InsertPickerRow(menu, menu->RowCount(), context, collection, game_id,
            InView(library, collection.id, game_id));
    menu->Add("library-pick-new", "+ " + Tr("New collection..."), {},
        [menu, context, game_id](ui::ActionRow*) {
            AskNewCollection(context, game_id,
                [menu, alive = menu->alive(), context, game_id](const Collection& created) {
                    // The last two rows are "New collection" and "Done".
                    if (alive->load())
                        InsertPickerRow(menu, menu->RowCount() - 2, context, created, game_id, true);
                });
        });
    menu->AddClosing("library-pick-done", Tr("Done"), {}, [] {});
    menu->Open();
}

void OpenLibraryOptions(MenuContext context, const std::string& game_id,
                        const std::string& game_title, const std::string& active_view)
{
    if (!IsLive(context))
        return;
    const UserLibrary library = LoadUserLibrary(CollectionsPath(), context.user_id);
    const Collection* active = FindCollection(library, active_view);
    auto* menu = new MenuView("library-options", game_id.empty() ? Tr("Library options") : game_title);
    if (!game_id.empty())
    {
        menu->AddClosing("library-option-favorite",
            Tr(IsFavorite(library, game_id) ? "Remove from favorites" : "Add to favorites"), {},
            [context, game_id] { ToggleFavoriteAndSave(context, game_id); });
        menu->AddClosing("library-option-collections", Tr("Collections..."),
            CollectionNames(library, game_id),
            [context, game_id, game_title] { OpenCollectionPicker(context, game_id, game_title); });
        if (active && InView(library, active->id, game_id))
            menu->AddClosing("library-option-remove", TrFormat("Remove from {0}", {active->name}), {},
                [context, game_id, collection = *active] {
                    RemoveFromCollection(context, collection, game_id);
                });
    }
    menu->AddClosing("library-option-new", Tr("New collection..."), {},
        [context] { AskNewCollection(context, {}); });
    if (active)
    {
        menu->AddClosing("library-option-rename", TrFormat("Rename {0}...", {active->name}), {},
            [context, collection = *active] { AskRename(context, collection); });
        menu->AddClosing("library-option-delete", TrFormat("Delete {0}", {active->name}), {},
            [context, collection = *active] { AskDelete(context, collection); },
            ui::ActionTone::Destructive);
    }
    menu->Open();
}

} // namespace opennow::library
