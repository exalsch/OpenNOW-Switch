#pragma once

#include "library_collections.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace opennow::library
{

// Who opened a menu. Each menu action checks first that the owner still exists
// and that the account is the same, so a late answer changes nothing.
struct MenuContext
{
    std::string user_id;
    std::uint64_t session_generation = 0;
    std::shared_ptr<std::atomic_bool> alive;
    std::function<void(const UserLibrary&)> changed; // after a successful save
};

// game_id is empty when no game has the focus.
void OpenLibraryOptions(MenuContext context, const std::string& game_id,
                        const std::string& game_title, const std::string& active_view);
void OpenCollectionPicker(MenuContext context, const std::string& game_id,
                          const std::string& game_title);
// Opens the keyboard for a new collection and makes it the active view.
void OpenNewCollection(MenuContext context);

// Returns true when the change is saved.
bool ToggleFavoriteAndSave(const MenuContext& context, const std::string& game_id);
// Saves only how the user looks at the library. Does not call changed.
bool SaveViewPreferences(const MenuContext& context, const ViewPreferences& view);

// The names of the collections that hold the game, with commas between them.
std::string CollectionNames(const UserLibrary& library, const std::string& game_id);

// Goes up with each saved change of favorites or collections. A view that was
// not on the screen compares it to find out that it must load again.
std::uint64_t ChangeRevision();

} // namespace opennow::library
