#pragma once

#include "library_collections.hpp"
#include "library_sort.hpp"
#include "ui_text_policy.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Pure rules for favorites, collections and library views. Nothing here saves:
// the caller changes a copy, saves it and keeps it only when the save worked.
namespace opennow::library
{

inline constexpr std::size_t kMaxCollections = 32;
inline constexpr std::size_t kMaxNameCodePoints = 24;

enum class NameError
{
    None,
    Empty,
    TooLong,
    Duplicate,
    LimitReached,
};

// Also removes the wide space (U+3000) that Asian keyboards enter.
inline std::string TrimName(const std::string& name)
{
    static constexpr std::string_view kSpaces[] = {" ", "\t", "\r", "\n", "\xe3\x80\x80"};
    std::string_view text = name;
    for (bool trimmed = true; trimmed;)
    {
        trimmed = false;
        for (const std::string_view space : kSpaces)
        {
            if (text.starts_with(space))
            {
                text.remove_prefix(space.size());
                trimmed = true;
            }
            if (text.ends_with(space))
            {
                text.remove_suffix(space.size());
                trimmed = true;
            }
        }
    }
    return std::string(text);
}

inline const Collection* FindCollection(const UserLibrary& library, const std::string& id)
{
    const auto found = std::find_if(library.collections.begin(), library.collections.end(),
        [&id](const Collection& collection) { return collection.id == id; });
    return found == library.collections.end() ? nullptr : &*found;
}

// The limit comes first, so that a caller can ask with an empty name before it
// opens the keyboard. A rename (renaming_id is set) ignores the limit.
inline NameError ValidateName(
    const UserLibrary& library, const std::string& name, const std::string& renaming_id = {})
{
    if (renaming_id.empty() && library.collections.size() >= kMaxCollections)
        return NameError::LimitReached;

    const std::string trimmed = TrimName(name);
    if (trimmed.empty())
        return NameError::Empty;
    if (ui::Utf8CodePointCount(trimmed) > kMaxNameCodePoints)
        return NameError::TooLong;

    const std::string key = LibrarySortKey(trimmed);
    for (const Collection& collection : library.collections)
        if (collection.id != renaming_id && LibrarySortKey(collection.name) == key)
            return NameError::Duplicate;
    return NameError::None;
}

// Adds or removes the game and returns true when it is in the list afterwards.
// Takes a copy because the caller can pass an element of the same list.
inline bool ToggleGameId(std::vector<std::string>& ids, std::string game_id)
{
    if (game_id.empty() || std::erase(ids, game_id) > 0)
        return false;
    ids.push_back(std::move(game_id));
    return true;
}

inline bool IsFavorite(const UserLibrary& library, const std::string& game_id)
{
    return std::find(library.favorites.begin(), library.favorites.end(), game_id) !=
        library.favorites.end();
}

// Returns the new state: true when the game is a favorite now.
inline bool ToggleFavorite(UserLibrary& library, const std::string& game_id)
{
    return ToggleGameId(library.favorites, game_id);
}

// Returns the new id, or an empty string when the name is not valid.
inline std::string CreateCollection(UserLibrary& library, const std::string& name)
{
    if (ValidateName(library, name) != NameError::None)
        return {};

    // One above the highest "c<number>". Longer numbers are not from this code.
    std::uint64_t highest = 0;
    for (const Collection& collection : library.collections)
    {
        const std::string& id = collection.id;
        if (id.size() < 2 || id.size() > 18 || id[0] != 'c' ||
            id.find_first_not_of("0123456789", 1) != std::string::npos)
            continue;
        highest = std::max<std::uint64_t>(highest, std::stoull(id.substr(1)));
    }
    const std::string id = "c" + std::to_string(highest + 1);
    library.collections.push_back({id, TrimName(name), {}});
    return id;
}

inline bool RenameCollection(UserLibrary& library, const std::string& id, const std::string& name)
{
    for (Collection& collection : library.collections)
    {
        if (collection.id != id)
            continue;
        if (ValidateName(library, name, id) != NameError::None)
            return false;
        collection.name = TrimName(name);
        return true;
    }
    return false;
}

// An active view that is deleted becomes "all". Favorites do not change.
inline bool DeleteCollection(UserLibrary& library, const std::string& id)
{
    const std::string deleted = id; // id can refer to library.view.active
    if (std::erase_if(library.collections,
            [&deleted](const Collection& collection) { return collection.id == deleted; }) == 0)
        return false;
    if (library.view.active == deleted)
        library.view.active = "all";
    return true;
}

// Returns the new state: true when the game is in the collection now.
inline bool ToggleInCollection(UserLibrary& library, const std::string& id, const std::string& game_id)
{
    for (Collection& collection : library.collections)
        if (collection.id == id)
            return ToggleGameId(collection.games, game_id);
    return false;
}

inline std::vector<std::string> ViewIds(const UserLibrary& library)
{
    std::vector<std::string> ids {"all", "favorites"};
    for (const Collection& collection : library.collections)
        ids.push_back(collection.id);
    return ids;
}

inline std::string NextView(const UserLibrary& library, const std::string& active)
{
    const std::vector<std::string> ids = ViewIds(library);
    const auto found = std::find(ids.begin(), ids.end(), active);
    if (found == ids.end() || found + 1 == ids.end())
        return ids.front();
    return *(found + 1);
}

// A view that does not exist holds no game. LoadUserLibrary and
// DeleteCollection make sure that the stored active view exists.
inline bool InView(const UserLibrary& library, const std::string& view, const std::string& game_id)
{
    if (view == "all")
        return true;
    if (view == "favorites")
        return IsFavorite(library, game_id);
    const Collection* collection = FindCollection(library, view);
    return collection && std::find(collection->games.begin(), collection->games.end(), game_id) !=
        collection->games.end();
}

// Moves favorites to the front and keeps the order inside both groups.
inline void PinFavorites(
    std::vector<std::size_t>& indices, const std::function<bool(std::size_t)>& favorite)
{
    std::stable_partition(indices.begin(), indices.end(), favorite);
}

// The row that takes the focus on the present page: the next row moved up into
// old_row, else the last row. No value means that the page is empty.
inline std::optional<std::size_t> FocusAfterRemoval(std::size_t old_row, std::size_t rows_left_on_page)
{
    if (rows_left_on_page == 0)
        return std::nullopt;
    return std::min(old_row, rows_left_on_page - 1);
}

// The game that takes the focus after favorites or collections changed: the
// same game while it is on the page, else the next row that is still there,
// else the previous one. page_moved means that the old page no longer exists,
// so the last row of the new page is the previous row. Empty for an empty page.
inline std::string KeptGame(const std::vector<std::string>& old_page,
    const std::vector<std::string>& new_page, const std::string& game_id, bool page_moved)
{
    const auto shown = [&new_page](const std::string& id) {
        return std::find(new_page.begin(), new_page.end(), id) != new_page.end();
    };
    if (shown(game_id))
        return game_id;

    const auto old = std::find(old_page.begin(), old_page.end(), game_id);
    if (!page_moved && old != old_page.end())
    {
        const auto next = std::find_if(old + 1, old_page.end(), shown);
        if (next != old_page.end())
            return *next;
        const auto previous = std::find_if(std::make_reverse_iterator(old), old_page.rend(), shown);
        if (previous != old_page.rend())
            return *previous;
    }
    const std::size_t old_row = page_moved ? new_page.size()
        : old == old_page.end() ? 0 : static_cast<std::size_t>(old - old_page.begin());
    const auto row = FocusAfterRemoval(old_row, new_page.size());
    return row ? new_page[*row] : std::string();
}

} // namespace opennow::library
