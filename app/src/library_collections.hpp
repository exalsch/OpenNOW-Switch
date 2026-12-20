#pragma once

#include <string>
#include <vector>

namespace opennow::library
{

struct Collection
{
    std::string id;
    std::string name;
    std::vector<std::string> games;
};

// Names instead of indices, so that a later reorder of the modes does not
// change the meaning of a stored file.
struct ViewPreferences
{
    std::string sort = "last_played";
    std::string store_filter = "all";
    std::string active = "all"; // "all", "favorites" or a collection id
};

struct UserLibrary
{
    std::vector<std::string> favorites;
    std::vector<Collection> collections;
    ViewPreferences view;
};

std::string CollectionsPath();

// Never fails: a missing or unreadable file gives an empty library and an
// entry with a wrong type is skipped. An active view that no longer exists
// loads as "all".
UserLibrary LoadUserLibrary(const std::string& path, const std::string& user_id);

// Replaces only what this module knows about this user. Other users and unknown
// fields stay. Returns false without a change to the stored data when the file
// cannot be read or written.
bool SaveUserLibrary(const std::string& path, const std::string& user_id, const UserLibrary& value);

} // namespace opennow::library
