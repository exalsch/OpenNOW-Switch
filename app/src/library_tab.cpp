#include "library_tab.hpp"

#include "app_state.hpp"
#include "cover_image_cache.hpp"
#include "game_detail_view.hpp"
#include "game_detail_policy.hpp"
#include "game_grid_navigation.hpp"
#include "library_menus.hpp"
#include "library_row_view.hpp"
#include "library_sort.hpp"
#include "library_timetable_policy.hpp"
#include "library_view_policy.hpp"
#include "library_view_strip.hpp"
#include "ui_action_guard.hpp"
#include "ui_helpers.hpp"
#include "localization.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace opennow
{
namespace
{

constexpr size_t kRowsPerPage = 15;
constexpr std::array<const char*, 6> kStoreFilters = {"All", "Steam", "Epic", "Ubisoft", "Xbox", "Battle.net"};
constexpr std::array<const char*, 4> kLibrarySortModes = {
    "Last Played", "Last Added", "A-Z", "Store"};
// The names in the collections file, in the order of the two lists above.
constexpr std::array<const char*, 6> kStoreFilterNames = {
    "all", "steam", "epic", "ubisoft", "xbox", "battle_net"};
constexpr std::array<const char*, 4> kSortNames = {"last_played", "last_added", "title", "store"};
constexpr const char* kStar = "\u2605";
constexpr float kPreviewWidth = 484;

// An unknown name gives the first entry, which is the default.
template <std::size_t Size>
std::size_t NameIndex(const std::array<const char*, Size>& names, const std::string& name)
{
    const auto found = std::find(names.begin(), names.end(), name);
    return found == names.end() ? 0 : static_cast<std::size_t>(found - names.begin());
}

void SetToolbarCaption(ui::ActionRow* control, const std::string& text)
{
    control->SetTitle(text);
    control->setWidth(ui::TextWidth(text, 14, ui::FontRole::Medium) + 16);
}

brls::Label* MakeParagraph(const std::string& text, float bottom_margin = 16.0f, float font_size = 18.0f)
{
    auto* label = ui::MakeLabel(Tr(text), font_size, ui::Muted());
    label->setMarginBottom(bottom_margin);
    return label;
}

std::string ToLower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

bool ContainsText(const std::string& haystack, const std::string& needle)
{
    return ToLower(haystack).find(ToLower(needle)) != std::string::npos;
}

std::string PrimaryStore(const GameInfo& game)
{
    for (const auto& store : game.available_stores)
        if (!game_detail::IsUnknownMetadata(store))
            return store;
    return Tr("Unknown store");
}

std::string GameIdentity(const GameInfo& game)
{
    return game.uuid.empty() ? game.id : game.uuid;
}

bool MatchesStoreFilter(const GameInfo& game, size_t filter_index)
{
    if (filter_index == 0 || filter_index >= kStoreFilters.size())
        return true;

    const std::string filter = kStoreFilters[filter_index];
    if (ContainsText(PrimaryStore(game), filter) || ContainsText(game.publisher, filter))
        return true;

    for (const std::string& store : game.available_stores)
    {
        if (ContainsText(store, filter))
            return true;
    }

    if (filter == "Battle.net")
        return ContainsText(PrimaryStore(game), "battle") || ContainsText(game.publisher, "blizzard");

    return false;
}

} // namespace

LibraryTab::LibraryTab()
    : brls::Box(brls::Axis::COLUMN)
{
    setId("library");
    setPadding(10, 48, 14, 48);
    setBackgroundColor(ui::Ground());
    library_session_generation_ = AppState::Instance().session_generation();

    auto* body = new brls::Box(brls::Axis::ROW);
    body->setGrow(1);
    auto* timetable = new brls::Box(brls::Axis::COLUMN);
    timetable->setWidth(660);
    timetable->setShrink(0);
    timetable->setMarginRight(40);
    heading_ = ui::MakeLabel(Tr("My Library"), 28, ui::Text(), ui::FontRole::Heading);
    heading_->setGrow(1);
    heading_->setShrink(1);
    heading_->setSingleLine(true);

    auto make_control = [](const std::string& id, const std::string& text, float width,
                           std::function<bool(brls::View*)> action) {
        auto* control = new ui::ActionRow(text, {}, std::move(action));
        control->setId(id);
        control->setWidth(width > 0 ? width : ui::TextWidth(text, 14, ui::FontRole::Medium) + 16);
        control->setHeight(38);
        control->setPadding(0, 8, 0, 8);
        return control;
    };
    search_button_ = make_control("library-search", "Y  " + Tr("Search"), 0,
        [this](brls::View*) { return RunUiAction("library.search.button", [this] { BeginSearch(); }); });
    filter_button_ = make_control("library-filter", "ZL  " + Tr("All"), 0,
        [this](brls::View*) { return RunUiAction("library.filter.button", [this] { CycleStoreFilter(); }); });
    sort_button_ = make_control("library-sort", "ZR  " + Tr("Last Played"), 0,
        [this](brls::View*) { return RunUiAction("library.sort.button", [this] { CycleSortMode(); }); });
    more_button_ = make_control("library-more", "X  " + Tr("More"), 0,
        [this](brls::View*) { return RunUiAction("library.more.button", [this] { LoadMoreOrRefresh(); }); });
    toolbar_buttons_ = {search_button_, filter_button_, sort_button_, more_button_};
    for (auto* control : {search_button_, filter_button_, sort_button_, more_button_})
    {
        control->SetFontSize(14);
        control->setPadding(0, 4, 0, 4);
    }
    auto* toolbar = new brls::Box(brls::Axis::ROW);
    toolbar->setHeight(38);
    toolbar->setShrink(0);
    toolbar->setAlignItems(brls::AlignItems::CENTER);
    toolbar->setMarginBottom(4);
    heading_->setGrow(0);
    heading_->setMarginBottom(8);
    timetable->addView(heading_);
    view_strip_ = new LibraryViewStrip(
        [this](const std::string& view) { SelectView(view); },
        [this] {
            DeferListChange("library.view.new", [this] { library::OpenNewCollection(MakeMenuContext()); });
        });
    view_strip_->setMarginBottom(6);
    view_strip_->setVisibility(brls::Visibility::GONE);
    timetable->addView(view_strip_);
    toolbar->setMarginBottom(8);
    for (size_t i = 0; i < toolbar_buttons_.size(); ++i)
    {
        toolbar_buttons_[i]->setMarginRight(i + 1 < toolbar_buttons_.size() ? 8 : 0);
        toolbar->addView(toolbar_buttons_[i]);
    }
    timetable->addView(toolbar);

    status_label_ = MakeParagraph(
        "Open Settings > Account to connect GeForce NOW and load your library.",
        8.0f, 14.0f);
    status_label_->setId("library-status");
    status_label_->setWidthPercentage(100);
    status_label_->setMaxHeight(60);
    timetable->addView(status_label_);

    scrolling_frame_ = new ui::FadingScrollFrame();
    scrolling_frame_->setGrow(1.0f);
    scrolling_frame_->setScrollingIndicatorVisible(false);
    scrolling_frame_->setScrollingBehavior(brls::ScrollingBehavior::CENTERED);

    list_container_ = new brls::Box(brls::Axis::COLUMN);
    list_container_->setId("library-list");
    list_container_->setPadding(4, 4, 8, 4);
    scrolling_frame_->setContentView(list_container_);
    timetable->addView(scrolling_frame_);
    auto* paging = new brls::Box(brls::Axis::ROW);
    paging->setMarginTop(8);
    previous_button_ = make_control("library-previous", Tr("Previous page"), 320,
        [this](brls::View*) { return RunUiAction("library.previous.button", [this] { PreviousPage(); }); });
    previous_button_->setMarginRight(20);
    next_button_ = make_control("library-next", Tr("More / Refresh"), 320,
        [this](brls::View*) { return RunUiAction("library.next.button", [this] { LoadMoreOrRefresh(); }); });
    paging->addView(previous_button_);
    paging->addView(next_button_);
    timetable->addView(paging);
    hints_ = new brls::Box(brls::Axis::ROW);
    hints_->setId("library-hints");
    hints_->setHeight(16);
    hints_->setShrink(0);
    hints_->setMarginTop(6);
    hints_->setAlignItems(brls::AlignItems::CENTER);
    hints_->setVisibility(brls::Visibility::GONE);
    timetable->addView(hints_);
    body->addView(timetable);

    preview_container_ = new brls::Box(brls::Axis::COLUMN);
    preview_container_->setGrow(1);
    preview_container_->setShrink(1);
    preview_container_->setPaddingTop(6);
    preview_image_ = new CachedImage();
    preview_image_->setId("library-preview-image");
    preview_image_->setWidthPercentage(100);
    preview_image_->setHeight(272);
    preview_image_->setShrink(0);
    preview_image_->setCornerRadius(12);
    preview_image_->setScalingType(brls::ImageScalingType::FILL);
    preview_image_->setMarginBottom(10);
    preview_container_->addView(preview_image_);
    selection_label_ = ui::MakeLabel(Tr("Now selected"), 12, ui::Green(), ui::FontRole::Medium);
    selection_label_->setHeight(18);
    preview_container_->addView(selection_label_);
    preview_title_ = ui::MakeLabel({}, 28, ui::Text(), ui::FontRole::Heading);
    preview_title_->setId("library-preview-title");
    preview_title_->setWidthPercentage(100);
    preview_title_->setHeight(40);
    preview_title_->setSingleLine(true);
    preview_container_->addView(preview_title_);
    auto metadata = [this](const std::string& id) {
        auto* label = ui::MakeLabel({}, 14, ui::Muted());
        label->setId(id);
        label->setWidthPercentage(100);
        label->setHeight(20);
        label->setSingleLine(true);
        preview_container_->addView(label);
        return label;
    };
    preview_last_played_ = metadata("library-preview-last-played");
    preview_store_ = metadata("library-preview-store");
    preview_membership_ = metadata("library-preview-membership");
    preview_tags_ = new brls::Box(brls::Axis::ROW);
    preview_tags_->setId("library-preview-tags");
    preview_tags_->setHeight(22);
    preview_tags_->setShrink(0);
    preview_tags_->setMarginTop(4);
    preview_tags_->setVisibility(brls::Visibility::GONE);
    preview_container_->addView(preview_tags_);
    stream_summary_ = new ui::NextStreamSummaryView(LoadStreamSettings());
    stream_summary_->setMarginTop(8);
    preview_container_->addView(stream_summary_);
    preview_container_->setVisibility(brls::Visibility::INVISIBLE);
    body->addView(preview_container_);
    addView(body);

    registerAction("Search", brls::BUTTON_Y, [this](brls::View* view) {
        (void)view;
        return RunUiAction("library.search.hotkey", [this]() { BeginSearch(); });
    }, false, false);

    registerAction("Login / More / Refresh", brls::BUTTON_X, [this](brls::View* view) {
        (void)view;
        return RunUiAction("library.more.hotkey", [this]() { LoadMoreOrRefresh(); });
    }, false, false);

    registerAction("Store Filter", brls::BUTTON_LT, [this](brls::View* view) {
        (void)view;
        return RunUiAction("library.filter.hotkey", [this]() { CycleStoreFilter(); });
    }, false, false);

    registerAction("Sort", brls::BUTTON_RT, [this](brls::View* view) {
        (void)view;
        return RunUiAction("library.sort.hotkey", [this]() { CycleSortMode(); });
    }, false, false);

    // Hidden in the shell footer. The hint line below the list names them.
    registerAction("Library Options", brls::BUTTON_LSB, [this](brls::View*) {
        return RunUiAction("library.options.hotkey", [this] { OpenOptions(); });
    }, true, false);

    registerAction("Next View", brls::BUTTON_BACK, [this](brls::View*) {
        return RunUiAction("library.view.hotkey", [this] {
            // Minus and Plus together restore the minimized queue.
            if (!IsQueueMinimized())
                SelectView(library::NextView(library_, library_.view.active));
        });
    }, true, false);

    // Takes the navigation event that the D-pad sends with a page change. The
    // stick sends only this event, so it still navigates as before.
    for (const auto button : {brls::BUTTON_NAV_LEFT, brls::BUTTON_NAV_RIGHT})
        registerAction("", button, [this](brls::View*) {
            return std::exchange(skip_dpad_navigation_, false);
        }, true, false);
    WireNavigation();
}

LibraryTab::~LibraryTab()
{
    alive_->store(false);
    LogUiAction("library", "destroy");
}

void LibraryTab::BeginSearch()
{
    if (page_pending_)
        return;
    const auto alive = alive_;
    const auto generation = AppState::Instance().session_generation();
    brls::Application::giveFocus(search_button_);
    brls::Application::getImeManager()->openForText(
        [this, alive, generation](std::string text) {
            if (!alive->load() || AppState::Instance().session_generation() != generation)
                return;
            RunUiAction("library.search.result", [this, text = std::move(text)]() mutable {
                MoveFocusBeforeDestroy(list_container_, search_button_);
                search_query_ = std::move(text);
                page_index_ = 0;
                RebuildList();
            });
        },
        "Search Library", "Enter a title to filter your games", 64, search_query_);
}

void LibraryTab::willAppear(bool resetState)
{
    brls::Box::willAppear(resetState);
    ShowLibrary();
}

void LibraryTab::onChildFocusGained(brls::View* directChild, brls::View* focusedView)
{
    brls::Box::onChildFocusGained(directChild, focusedView);
    if (rebuilding_ || return_pending_)
        return;
    const bool session_changed =
        library_session_generation_ != AppState::Instance().session_generation();
    if (!session_changed && !rebuild_pending_ && collections_revision_ == library::ChangeRevision())
        return;

    // The page above this one is closing. Its focus change still runs, so the
    // rows must stay until it is over.
    return_pending_ = true;
    const auto alive = alive_;
    brls::sync([this, alive] {
        if (!alive->load())
            return;
        return_pending_ = false;
        RunUiAction("library.return", [this] {
            if (library_session_generation_ != AppState::Instance().session_generation())
                ShowLibrary();
            else if (collections_revision_ != library::ChangeRevision())
                RebuildList(ListFocus::KeepPage); // a game can have left the page
            else
                RebuildList(); // the waiting rebuild with the mode it was given
        });
    });
}

void LibraryTab::ShowLibrary()
{
    EnsureSessionLoaded();
    auto& state = AppState::Instance();
    if (library_session_generation_ != state.session_generation())
    {
        library_session_generation_ = state.session_generation();
        selected_identity_.clear();
        page_index_ = 0;
        last_library_sync_ = {};
    }
    games_ = state.HasSession() ? state.library_games() : std::vector<GameInfo>{};
    stream_summary_->Update(LoadStreamSettings());
    RebuildList();
    const bool displayed_cached_library = !games_.empty();

    const auto now = std::chrono::steady_clock::now();
    const bool server_refresh_due =
        last_library_sync_.time_since_epoch().count() == 0 ||
        now - last_library_sync_ >= std::chrono::minutes(2);
    if (state.HasSession() && !state.session()->reauthentication_required &&
        !loading_ && (!displayed_cached_library || server_refresh_due))
        ReloadLibrary(displayed_cached_library);
}

void LibraryTab::EnsureSessionLoaded()
{
    auto& state = AppState::Instance();
    if (state.IsSessionLoaded())
        return;

    AuthSession session;
    if (client_.LoadSavedSession(session))
        state.SetSession(std::move(session));
    else
        state.MarkSessionLoaded();
}

void LibraryTab::UpdateSessionUi()
{
    const auto& state = AppState::Instance();
    if (!state.HasSession())
    {
        status_label_->setText(Tr("Open Settings > Account to connect GeForce NOW and load your library."));
        return;
    }

    const AuthSession& session = *state.session();

    if (session.reauthentication_required)
    {
        status_label_->setText(
            Tr("Reconnect this account from Settings > Account before refreshing the library."));
    }
}

void LibraryTab::ReloadLibrary(bool background)
{
    auto& state = AppState::Instance();
    if (loading_ || !state.HasSession() || state.session()->reauthentication_required)
    {
        UpdateSessionUi();
        RebuildList();
        return;
    }

    loading_ = true;
    // Throttle automatic retries even when NVIDIA temporarily rejects a
    // refresh, otherwise every tab appearance immediately repeats it.
    last_library_sync_ = std::chrono::steady_clock::now();
    status_label_->setText(Tr("Syncing your GeForce NOW library..."));

    AuthSession session = *state.session();
    const auto generation = state.session_generation();
    GfnClient client = client_;
    const auto alive = alive_;
    brls::async([this, alive, client, session = std::move(session), background, generation]() mutable {
        try
        {
            std::vector<GameInfo> games = client.FetchLibraryGames(session);
            brls::sync([this, alive, games = std::move(games), session = std::move(session), background, generation]() mutable {
                if (!alive->load())
                    return;
                auto& current = AppState::Instance();
                if (!current.IsCurrentSession(generation) ||
                    current.session()->user.user_id != session.user.user_id)
                {
                    loading_ = false;
                    return;
                }
                games_ = std::move(games);
                last_library_sync_ = std::chrono::steady_clock::now();
                current.SetSession(std::move(session));
                current.SetLibraryGames(games_);
                loading_ = false;
                library_session_generation_ = generation;
                RebuildList();
                if (!background)
                    brls::Application::notify("Library refreshed");
            });
        }
        catch (const std::exception& ex)
        {
            const std::string error = ex.what();
            brls::sync([this, alive, error, background, generation]() {
                if (!alive->load())
                    return;
                loading_ = false;
                if (!AppState::Instance().IsCurrentSession(generation))
                    return;
                if (background && !games_.empty())
                {
                    status_label_->setText(
                        Tr("Showing cached library. NVIDIA background refresh is temporarily unavailable."));
                    return;
                }
                ShowError("Library Sync Failed", error);
                UpdateSessionUi();
            });
        }
    }, false);
}

bool LibraryTab::CollectionsEnabled() const
{
    const auto& session = AppState::Instance().session();
    return session && !session->user.user_id.empty();
}

library::MenuContext LibraryTab::MakeMenuContext()
{
    const auto& state = AppState::Instance();
    library::MenuContext context;
    context.user_id = state.HasSession() ? state.session()->user.user_id : "";
    context.session_generation = state.session_generation();
    context.alive = alive_;
    context.changed = [this](const library::UserLibrary& value) { ApplyUserLibrary(value); };
    return context;
}

void LibraryTab::LoadCollections()
{
    const auto generation = AppState::Instance().session_generation();
    const bool session_changed = collections_generation_ != generation;
    if (!session_changed && collections_revision_ == library::ChangeRevision())
        return;
    collections_generation_ = generation;
    collections_revision_ = library::ChangeRevision();
    if (!CollectionsEnabled())
    {
        library_ = {};
        return;
    }

    auto stored = library::LoadUserLibrary(
        library::CollectionsPath(), AppState::Instance().session()->user.user_id);
    if (!session_changed)
    {
        TakeUserLibrary(std::move(stored));
        return;
    }
    library_ = std::move(stored);
    stored_active_view_ = library_.view.active;
    sort_mode_index_ = NameIndex(kSortNames, library_.view.sort);
    store_filter_index_ = NameIndex(kStoreFilterNames, library_.view.store_filter);
}

bool LibraryTab::TakeUserLibrary(library::UserLibrary value)
{
    const std::string shown = library_.view.active;
    // A menu changes the active view when it creates or deletes a collection.
    // Keep the shown view in all other cases, also when it could not be saved.
    if (value.view.active == stored_active_view_ &&
        (shown == "all" || shown == "favorites" || library::FindCollection(value, shown)))
        value.view.active = shown;
    else
        stored_active_view_ = value.view.active;
    library_ = std::move(value);
    return library_.view.active != shown;
}

void LibraryTab::ApplyUserLibrary(library::UserLibrary value)
{
    collections_revision_ = library::ChangeRevision();
    const bool view_changed = TakeUserLibrary(std::move(value));
    RebuildList(view_changed ? ListFocus::FirstRow : ListFocus::KeepPage);
}

void LibraryTab::SaveView()
{
    library_.view.sort = kSortNames[sort_mode_index_];
    library_.view.store_filter = kStoreFilterNames[store_filter_index_];
    if (!CollectionsEnabled())
        return;
    if (library::SaveViewPreferences(MakeMenuContext(), library_.view))
    {
        stored_active_view_ = library_.view.active;
        view_save_failed_ = false;
    }
    else if (!view_save_failed_)
    {
        // Sort, filter and views must work without storage, so the present view
        // stays and one message is enough.
        view_save_failed_ = true;
        brls::Application::notify(Tr("The library view could not be saved. Check the SD card."));
    }
}

void LibraryTab::DeferListChange(const std::string& action, std::function<void()> change)
{
    if (page_pending_ || !CollectionsEnabled())
        return;
    // This runs inside the callback of a row or a chip that the change can
    // replace.
    page_pending_ = true;
    const auto alive = alive_;
    const auto generation = AppState::Instance().session_generation();
    brls::sync([this, alive, generation, action, change = std::move(change)] {
        if (!alive->load())
            return;
        page_pending_ = false;
        if (AppState::Instance().IsCurrentSession(generation))
            RunUiAction(action, change);
    });
}

void LibraryTab::SelectView(const std::string& view)
{
    DeferListChange("library.view", [this, view] {
        const auto views = library::ViewIds(library_);
        if (std::find(views.begin(), views.end(), view) == views.end())
            return;
        library_.view.active = view;
        SaveView();
        RebuildList(ListFocus::FirstRow);
    });
}

void LibraryTab::ToggleFavorite(const std::string& identity)
{
    DeferListChange("library.favorite", [this, identity] {
        library::ToggleFavoriteAndSave(MakeMenuContext(), identity);
    });
}

void LibraryTab::OpenOptions()
{
    if (page_pending_ || !CollectionsEnabled())
        return;
    std::string identity, title;
    const auto row = std::find(rows_.begin(), rows_.end(), brls::Application::getCurrentFocus());
    if (row != rows_.end())
    {
        identity = row_identities_[static_cast<size_t>(row - rows_.begin())];
        const auto game = std::find_if(games_.begin(), games_.end(), [&identity](const GameInfo& value) {
            return GameIdentity(value) == identity;
        });
        if (game == games_.end())
            return;
        title = game->title;
    }
    library::OpenLibraryOptions(MakeMenuContext(), identity, title, library_.view.active);
}

bool LibraryTab::IsCovered()
{
    auto* focus = brls::Application::getCurrentFocus();
    auto* activity = getParentActivity();
    if (!focus || !activity || focus->getParentActivity() == activity)
        return false;
    const auto stack = brls::Application::getActivitiesStack();
    return std::find(stack.begin(), stack.end(), activity) != stack.end();
}

void LibraryTab::WireNavigation()
{
    std::vector<std::vector<brls::View*>> navigation_rows;
    const bool has_views = view_strip_->getVisibility() == brls::Visibility::VISIBLE;
    if (has_views)
        navigation_rows.push_back(view_strip_->Chips());
    navigation_rows.push_back(toolbar_buttons_);
    for (auto* row : rows_)
        navigation_rows.push_back({row});
    navigation_rows.push_back({previous_button_, next_button_});
    WireVerticalGridNavigation(navigation_rows);
    if (has_views)
        for (auto* control : toolbar_buttons_)
            control->setCustomNavigationRoute(brls::FocusDirection::UP, view_strip_->ActiveChip());
}

void LibraryTab::UpdateViewControls()
{
    const bool enabled = CollectionsEnabled();
    const auto visibility = enabled ? brls::Visibility::VISIBLE : brls::Visibility::GONE;
    if (!enabled)
        MoveFocusBeforeDestroy(view_strip_, search_button_);
    if (view_strip_->getVisibility() != visibility)
        view_strip_->setVisibility(visibility);
    if (hints_->getVisibility() != visibility)
        hints_->setVisibility(visibility);
    if (!enabled)
        return;

    std::unordered_set<std::string> owned;
    for (const auto& game : games_)
        owned.insert(GameIdentity(game));
    // A stored game that is not in the library now is not counted.
    const auto count = [&owned](const std::vector<std::string>& ids) {
        return static_cast<std::size_t>(std::count_if(ids.begin(), ids.end(),
            [&owned](const std::string& id) { return owned.contains(id); }));
    };
    std::vector<LibraryViewChip> chips {
        {"all", Tr("All"), games_.size()},
        {"favorites", std::string(kStar) + " " + Tr("Favorites"), count(library_.favorites)}};
    for (const auto& collection : library_.collections)
        chips.push_back({collection.id, collection.name, count(collection.games)});
    view_strip_->Update(chips, library_.view.active);

    if (hints_language_ == GetInterfaceLanguage())
        return;
    hints_language_ = GetInterfaceLanguage();
    hints_->clearViews();
    const std::array<std::pair<const char*, const char*>, 4> hints {{
        {"\u2212", "Next view"}, {"R3", "Favorite"}, {"L3", "Options"}, {"\u25C0 \u25B6", "Page"}}};
    for (const auto& [key, text] : hints)
    {
        const std::string caption = Tr(text);
        auto* key_label = ui::MakeLabel(key, 12, ui::Text(), ui::FontRole::Medium);
        key_label->setWidth(ui::TextWidth(key, 12, ui::FontRole::Medium) + 4);
        auto* label = ui::MakeLabel(caption, 12, ui::Muted());
        label->setWidth(ui::TextWidth(caption, 12, ui::FontRole::Body) + 4);
        label->setMarginLeft(4);
        label->setMarginRight(18);
        for (auto* part : {key_label, label})
        {
            part->setSingleLine(true);
            part->setShrink(0);
            hints_->addView(part);
        }
    }
}

void LibraryTab::RebuildList(ListFocus focus_mode)
{
    if (rebuilding_)
        return;
    focus_mode = std::max(focus_mode, pending_focus_mode_);
    if (IsCovered())
    {
        // A dialog or the detail page is open. Borealis keeps a pointer to the
        // row that gets the focus back, so the rows must live until then.
        rebuild_pending_ = true;
        pending_focus_mode_ = focus_mode;
        return;
    }
    rebuild_pending_ = false;
    pending_focus_mode_ = ListFocus::FollowGame;
    rebuilding_ = true;
    struct ResetFlag { bool& flag; ~ResetFlag() { flag = false; } } reset {rebuilding_};

    LoadCollections();
    if (focus_mode == ListFocus::FirstRow)
    {
        page_index_ = 0;
        selected_identity_.clear();
    }
    const bool restore_row_focus = IsViewInside(
        focus_mode == ListFocus::FirstRow ? static_cast<brls::View*>(this) : list_container_,
        brls::Application::getCurrentFocus());
    const float previous_offset = scrolling_frame_->getContentOffsetY();
    MoveFocusBeforeDestroy(list_container_, search_button_);
    setLastFocusedView(search_button_);
    list_container_->clearViews();
    rows_.clear();
    const auto previous_identities = std::exchange(row_identities_, {});
    UpdateViewControls();
    WireNavigation();
    page_pending_ = false;
    previous_button_->SetTitle(Tr("Previous page"));
    previous_button_->SetValue({});
    heading_->setText(Tr("My Library"));
    selection_label_->setText(Tr("Now selected"));
    SetToolbarCaption(search_button_, "Y  " + Tr("Search"));
    SetToolbarCaption(filter_button_, "ZL  " + Tr(kStoreFilters[store_filter_index_]));
    SetToolbarCaption(sort_button_, "ZR  " + Tr(kLibrarySortModes[sort_mode_index_]));
    SetToolbarCaption(more_button_, "X  " + Tr("More"));

    const auto& state = AppState::Instance();
    if (!state.HasSession())
    {
        selected_identity_.clear();
        filtered_count_ = 0;
        UpdatePreview();
        UpdateSessionUi();
        next_button_->SetTitle(Tr("Connect an account"));
        list_container_->addView(MakeParagraph(
            "After login, this screen will show your owned GeForce NOW titles with cover art and store labels.",
            0.0f));
        return;
    }

    std::vector<size_t> filtered_indices;
    const std::string lower_query = ToLower(search_query_);
    const std::string& active_view = library_.view.active;
    size_t view_count = 0;

    for (size_t i = 0; i < games_.size(); ++i)
    {
        const GameInfo& game = games_[i];
        if (!library::InView(library_, active_view, GameIdentity(game)))
            continue;
        ++view_count;
        const bool matches_query = lower_query.empty() || ToLower(game.title).find(lower_query) != std::string::npos;
        if (matches_query && MatchesStoreFilter(game, store_filter_index_))
        {
            filtered_indices.push_back(i);
        }
    }

    const auto now = std::chrono::system_clock::now();
    SortLibraryIndices(
        filtered_indices, games_, static_cast<LibrarySortMode>(sort_mode_index_));
    if (sort_mode_index_ == 0)
        std::stable_sort(filtered_indices.begin(), filtered_indices.end(), [this, now](size_t left, size_t right) {
            return library::PresentTimestamp(games_[left].last_played, now).bucket <
                library::PresentTimestamp(games_[right].last_played, now).bucket;
        });
    const auto is_favorite = [this](size_t index) {
        return library::IsFavorite(library_, GameIdentity(games_[index]));
    };
    const bool pin_favorites = sort_mode_index_ == 0 && active_view == "all";
    if (pin_favorites)
        library::PinFavorites(filtered_indices, is_favorite);

    filtered_count_ = filtered_indices.size();
    const size_t total_pages = std::max<size_t>(1, (filtered_count_ + kRowsPerPage - 1) / kRowsPerPage);
    const auto selected = std::find_if(filtered_indices.begin(), filtered_indices.end(), [this](size_t index) {
        return GameIdentity(games_[index]) == selected_identity_;
    });
    if (focus_mode != ListFocus::KeepPage && selected != filtered_indices.end())
        page_index_ = static_cast<size_t>(selected - filtered_indices.begin()) / kRowsPerPage;
    const bool page_gone = page_index_ >= total_pages;
    page_index_ = std::min(page_index_, total_pages - 1);
    const size_t page_start = std::min(filtered_count_, page_index_ * kRowsPerPage);
    const size_t page_end = std::min(filtered_count_, page_start + kRowsPerPage);
    for (size_t i = page_start; i < page_end; ++i)
        row_identities_.push_back(GameIdentity(games_[filtered_indices[i]]));
    if (focus_mode == ListFocus::KeepPage)
        selected_identity_ = library::KeptGame(
            previous_identities, row_identities_, selected_identity_, page_gone);
    status_label_->setText(TrFormat("{0} games · {1} matches · {2} · {3} · {4}/{5}", {
        std::to_string(games_.size()), std::to_string(filtered_count_),
        Tr(kLibrarySortModes[sort_mode_index_]), Tr(kStoreFilters[store_filter_index_]),
        std::to_string(page_index_ + 1), std::to_string(total_pages)}));
    UpdateSessionUi();
    next_button_->SetTitle(Tr(page_end < filtered_count_ ? "Next page" : "Refresh library"));
    previous_button_->SetValue(page_index_ > 0 ? std::to_string(page_index_) : "");
    SetToolbarCaption(more_button_, "X  " + Tr(page_end < filtered_count_ ? "More" : "Refresh"));

    if (filtered_indices.empty())
    {
        selected_identity_.clear();
        UpdatePreview();
        std::string empty_msg =
            "This account is logged in, but no owned games were returned by the current GeForce NOW library feed.";
        if (view_count > 0)
            empty_msg = search_query_.empty()
                ? "No game in this view matches the store filter."
                : "No games found matching your search.";
        else if (active_view == "favorites")
            empty_msg = "No favorites yet. Press R3 on a game to add it.";
        else if (active_view != "all")
            empty_msg = "This collection is empty. Press L3 on a game in another view and choose Collections.";
        auto* message = MakeParagraph(empty_msg, 0.0f);
        message->setId("library-empty");
        list_container_->addView(message);
        scrolling_frame_->setContentOffsetY(0, false);
        if (restore_row_focus)
            brls::Application::giveFocus(search_button_);
        return;
    }

    std::optional<library::DateBucket> previous_bucket;
    bool favorites_header = false;
    brls::View* selected_row = nullptr;
    const auto add_header = [this](const std::string& text) {
        auto* group = MakeParagraph(text, 2, 12);
        group->setHeight(16);
        group->setMarginTop(2);
        list_container_->addView(group);
    };
    for (size_t i = page_start; i < page_end; ++i)
    {
        const auto& game = games_[filtered_indices[i]];
        const auto timestamp = library::PresentTimestamp(game.last_played, now);
        const bool favorite = is_favorite(filtered_indices[i]);
        if (pin_favorites && favorite)
        {
            if (!favorites_header)
                add_header("Favorites");
            favorites_header = true;
        }
        else if (sort_mode_index_ == 0 && previous_bucket != timestamp.bucket)
        {
            add_header(library::BucketLabel(timestamp.bucket));
            previous_bucket = timestamp.bucket;
        }
        const auto identity = GameIdentity(game);
        auto* row = new LibraryRowView(
            {identity, game.title, PrimaryStore(game),
             game_detail::IsUnknownMetadata(game.membership_tier_label) ? "" : game.membership_tier_label,
             Tr(timestamp.label), game.image_url, favorite},
            [this, identity] { SelectGame(identity); },
            [this, identity] { OpenGameDialog(identity); });
        if (CollectionsEnabled())
        {
            // BUTTON_LEFT and BUTTON_RIGHT are only the D-pad. The stick sends
            // BUTTON_NAV_LEFT and BUTTON_NAV_RIGHT, so it never changes the page.
            row->registerAction("Previous Page", brls::BUTTON_LEFT, [this](brls::View*) {
                return RunUiAction("library.previous.dpad", [this] { ChangePageWithDpad(false); });
            }, true, false);
            row->registerAction("Next Page", brls::BUTTON_RIGHT, [this](brls::View*) {
                return RunUiAction("library.next.dpad", [this] { ChangePageWithDpad(true); });
            }, true, false);
            row->registerAction("Favorite", brls::BUTTON_RSB, [this, identity](brls::View*) {
                return RunUiAction("library.favorite.hotkey", [this, identity] { ToggleFavorite(identity); });
            }, true, false);
        }
        if (identity == selected_identity_)
            selected_row = row;
        list_container_->addView(row);
        rows_.push_back(row);
    }
    if (!selected_row)
        SelectGame(GameIdentity(games_[filtered_indices[page_start]]));
    else
        UpdatePreview();
    WireNavigation();
    scrolling_frame_->setContentOffsetY(0, false);
    if (focus_mode == ListFocus::KeepPage)
        scrolling_frame_->setContentOffsetY(previous_offset, false);
    setLastFocusedView(selected_row ? selected_row : rows_.front());
    if (restore_row_focus)
        brls::Application::giveFocus(selected_row ? selected_row : rows_.front());
}

void LibraryTab::LoadMoreOrRefresh()
{
    if (loading_ || page_pending_)
        return;

    if (!AppState::Instance().HasSession())
    {
        brls::Application::notify("Connect an account from Settings > Account");
        return;
    }

    if ((page_index_ + 1) * kRowsPerPage < filtered_count_)
    {
        ChangePage(page_index_ + 1);
        return;
    }

    ReloadLibrary();
}

void LibraryTab::PreviousPage()
{
    if (!loading_ && !page_pending_ && page_index_ > 0)
        ChangePage(page_index_ - 1);
}

void LibraryTab::NextPage()
{
    if (!loading_ && !page_pending_ && (page_index_ + 1) * kRowsPerPage < filtered_count_)
        ChangePage(page_index_ + 1);
}

void LibraryTab::ChangePageWithDpad(bool forward)
{
    if (forward)
        NextPage();
    else
        PreviousPage();
    // The D-pad also sends BUTTON_NAV_LEFT or BUTTON_NAV_RIGHT in the same
    // frame. ChangePage has moved the focus to the More button, so that
    // navigation would start there and move the focus or shake it.
    skip_dpad_navigation_ = page_pending_;
}

void LibraryTab::ChangePage(size_t page)
{
    page_pending_ = true;
    brls::Application::giveFocus(more_button_);
    const auto alive = alive_;
    const auto generation = AppState::Instance().session_generation();
    brls::sync([this, alive, generation, page] {
        if (!alive->load())
            return;
        page_pending_ = false;
        skip_dpad_navigation_ = false;
        if (!AppState::Instance().IsCurrentSession(generation))
            return;
        page_index_ = page;
        selected_identity_.clear();
        RebuildList();
        if (!rebuild_pending_ && !rows_.empty())
            brls::Application::giveFocus(rows_.front());
    });
}

void LibraryTab::SelectGame(const std::string& identity)
{
    selected_identity_ = identity;
    UpdatePreview();
}

void LibraryTab::UpdatePreview()
{
    const auto game = std::find_if(games_.begin(), games_.end(), [this](const GameInfo& value) {
        return GameIdentity(value) == selected_identity_;
    });
    if (!AppState::Instance().IsCurrentSession(library_session_generation_) ||
        game == games_.end() || selected_identity_.empty())
    {
        preview_container_->setVisibility(brls::Visibility::INVISIBLE);
        if (!preview_identity_.empty())
            SetCachedCoverImage(preview_image_, {});
        preview_identity_.clear();
        preview_image_url_.clear();
        preview_title_->setText({});
        return;
    }
    preview_container_->setVisibility(brls::Visibility::VISIBLE);
    if (preview_identity_ != selected_identity_ || preview_image_url_ != game->image_url)
    {
        SetCachedCoverImage(preview_image_, game->image_url);
        preview_identity_ = selected_identity_;
        preview_image_url_ = game->image_url;
    }
    preview_title_->setText(game->title);
    preview_store_->setText(Tr("Store") + " · " + PrimaryStore(*game));
    preview_membership_->setText(game_detail::IsUnknownMetadata(game->membership_tier_label) ? "" :
        Tr("Membership") + " · " + game->membership_tier_label);
    preview_last_played_->setText(Tr("Last played") + " · " +
        game_detail::FormatLastPlayed(game->last_played));
    UpdatePreviewTags();
}

void LibraryTab::UpdatePreviewTags()
{
    std::vector<std::string> tags;
    const bool favorite = library::IsFavorite(library_, selected_identity_);
    if (favorite)
        tags.push_back(std::string(kStar) + " " + Tr("Favorite"));
    for (const auto& collection : library_.collections)
        if (library::InView(library_, collection.id, selected_identity_))
            tags.push_back(collection.name);
    if (tags == shown_tags_)
        return;
    shown_tags_ = tags;
    preview_tags_->clearViews();
    preview_tags_->setVisibility(tags.empty() ? brls::Visibility::GONE : brls::Visibility::VISIBLE);

    // One line only. The last tag counts the collections that do not fit.
    constexpr float kMoreWidth = 48;
    float used = 0;
    for (size_t i = 0; i < tags.size(); ++i)
    {
        std::string text = tags[i];
        float width = ui::TextWidth(text, 12, ui::FontRole::Medium) + 24;
        const bool last = i + 1 == tags.size();
        const bool fits = used + width <= kPreviewWidth - (last ? 0 : kMoreWidth);
        if (!fits)
        {
            text = "+" + std::to_string(tags.size() - i);
            width = ui::TextWidth(text, 12, ui::FontRole::Medium) + 24;
        }
        const bool star = favorite && i == 0;
        auto* tag = new brls::Box(brls::Axis::ROW);
        tag->setHeight(22);
        tag->setWidth(width);
        tag->setShrink(0);
        tag->setMarginRight(6);
        tag->setPadding(0, 10, 0, 10);
        tag->setAlignItems(brls::AlignItems::CENTER);
        tag->setCornerRadius(11);
        tag->setBorderThickness(1);
        tag->setBorderColor(star ? nvgRGB(122, 100, 32) : ui::Rule());
        auto* label = ui::MakeLabel(text, 12, star ? ui::Star() : ui::Muted(), ui::FontRole::Medium);
        label->setWidth(width - 20);
        label->setSingleLine(true);
        tag->addView(label);
        preview_tags_->addView(tag);
        used += width + 6;
        if (!fits)
            break;
    }
}

void LibraryTab::CycleStoreFilter()
{
    if (page_pending_)
        return;
    MoveFocusBeforeDestroy(list_container_, filter_button_);
    store_filter_index_ = (store_filter_index_ + 1) % kStoreFilters.size();
    page_index_ = 0;
    SaveView();
    RebuildList();
    brls::Application::notify("Store filter: " + std::string(kStoreFilters[store_filter_index_]));
}

void LibraryTab::CycleSortMode()
{
    if (page_pending_)
        return;
    MoveFocusBeforeDestroy(list_container_, sort_button_);
    sort_mode_index_ = (sort_mode_index_ + 1) % kLibrarySortModes.size();
    page_index_ = 0;
    SaveView();
    RebuildList();
    brls::Application::notify("Sort: " + std::string(kLibrarySortModes[sort_mode_index_]));
}

bool LibraryTab::OpenGameDialog(const std::string& identity)
{
    if (!AppState::Instance().IsCurrentSession(library_session_generation_))
        return false;
    const auto game = std::find_if(games_.begin(), games_.end(), [&identity](const GameInfo& value) {
        return GameIdentity(value) == identity;
    });
    if (game == games_.end())
        return false;

    brls::Application::pushActivity(new brls::Activity(new GameDetailView(
        client_,
        MakeLibraryGameDetail(*game))));
    return true;
}

} // namespace opennow
