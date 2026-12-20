#pragma once

#include "gfn_client.hpp"
#include "library_menus.hpp"
#include "models.hpp"
#include "ui_theme.hpp"

#include <borealis.hpp>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace opennow
{

class CachedImage;
class LibraryViewStrip;

class LibraryTab : public brls::Box
{
  public:
    LibraryTab();
    ~LibraryTab() override;

    void willAppear(bool resetState) override;
    void onChildFocusGained(brls::View* directChild, brls::View* focusedView) override;

  private:
    // A rebuild that has to wait keeps the strongest (last listed) of the modes
    // it was given. When the list shows again, a change of the favorites or
    // collections adds KeepPage.
    enum class ListFocus
    {
        FollowGame, // show the page of the selected game
        KeepPage,   // stay on the page, select a neighbour of a game that left
        FirstRow,   // page 0 and first row
    };

    void ShowLibrary();
    void EnsureSessionLoaded();
    void UpdateSessionUi();
    void ReloadLibrary(bool background = false);
    void BeginSearch();
    void RebuildList(ListFocus focus_mode = ListFocus::FollowGame);
    // True while another activity is above the page of this tab.
    bool IsCovered();
    void WireNavigation();
    void UpdateViewControls();
    bool CollectionsEnabled() const;
    library::MenuContext MakeMenuContext();
    void LoadCollections();
    // Returns true when another view must be shown.
    bool TakeUserLibrary(library::UserLibrary value);
    void ApplyUserLibrary(library::UserLibrary value);
    void SaveView();
    void DeferListChange(const std::string& action, std::function<void()> change);
    void SelectView(const std::string& view);
    void ToggleFavorite(const std::string& identity);
    void OpenOptions();
    void LoadMoreOrRefresh();
    void PreviousPage();
    void NextPage();
    void ChangePageWithDpad(bool forward);
    void ChangePage(size_t page);
    void SelectGame(const std::string& identity);
    void UpdatePreview();
    void UpdatePreviewTags();
    void CycleStoreFilter();
    void CycleSortMode();
    bool OpenGameDialog(const std::string& identity);

    GfnClient client_;
    std::vector<GameInfo> games_;
    library::UserLibrary library_;
    std::vector<brls::View*> rows_;
    std::vector<std::string> row_identities_; // one for each entry of rows_
    std::vector<brls::View*> toolbar_buttons_;
    brls::Label* heading_               = nullptr;
    brls::Label* selection_label_       = nullptr;
    brls::Label* status_label_          = nullptr;
    ui::ActionRow* search_button_      = nullptr;
    ui::ActionRow* filter_button_      = nullptr;
    ui::ActionRow* sort_button_        = nullptr;
    ui::ActionRow* more_button_        = nullptr;
    ui::ActionRow* previous_button_    = nullptr;
    ui::ActionRow* next_button_        = nullptr;
    LibraryViewStrip* view_strip_      = nullptr;
    brls::Box* hints_                  = nullptr;
    brls::ScrollingFrame* scrolling_frame_ = nullptr;
    brls::Box* list_container_          = nullptr;
    brls::Box* preview_container_       = nullptr;
    CachedImage* preview_image_        = nullptr;
    brls::Label* preview_title_         = nullptr;
    brls::Label* preview_store_         = nullptr;
    brls::Label* preview_membership_    = nullptr;
    brls::Label* preview_last_played_   = nullptr;
    brls::Box* preview_tags_            = nullptr;
    ui::NextStreamSummaryView* stream_summary_ = nullptr;
    bool loading_                       = false;
    bool rebuilding_                    = false;
    bool page_pending_                 = false;
    bool rebuild_pending_              = false;
    bool return_pending_               = false;
    bool view_save_failed_             = false;
    bool skip_dpad_navigation_         = false;
    ListFocus pending_focus_mode_      = ListFocus::FollowGame;
    std::shared_ptr<std::atomic_bool> alive_ = std::make_shared<std::atomic_bool>(true);
    std::string search_query_           = "";
    size_t page_index_                  = 0;
    size_t filtered_count_              = 0;
    size_t store_filter_index_          = 0;
    size_t sort_mode_index_             = 0;
    std::string selected_identity_;
    std::string preview_identity_;
    std::string preview_image_url_;
    std::uint64_t library_session_generation_ = 0;
    std::optional<std::uint64_t> collections_generation_;
    std::uint64_t collections_revision_ = 0;
    std::string stored_active_view_     = "all";
    std::string hints_language_;
    std::vector<std::string> shown_tags_;
    std::chrono::steady_clock::time_point last_library_sync_ {};
};

} // namespace opennow
