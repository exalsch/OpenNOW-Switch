#include "localization.hpp"

#include <cassert>
#include <set>
#include <string>
#include <vector>

namespace
{

// The texts of the library views, favorites and collections.
const std::vector<std::string> kCollectionTexts = {
    "All",
    "Favorites",
    "Favorite",
    "New collection",
    "New collection...",
    "Next view",
    "Options",
    "Page",
    "Library options",
    "Add to favorites",
    "Remove from favorites",
    "Collections",
    "Collections...",
    "Remove from {0}",
    "Rename {0}...",
    "Delete {0}",
    "Delete",
    "Done",
    "Enter a collection name",
    "Rename collection",
    "Delete the collection \"{0}\"? Its games stay in your library.",
    "Added to favorites",
    "Removed from favorites",
    "Removed from {0}",
    "Collection created",
    "Collection renamed",
    "Collection deleted",
    "Enter a name with 1 to 24 characters.",
    "A collection with this name already exists.",
    "You can create at most 32 collections.",
    "Favorites and collections could not be saved. Check the SD card.",
    "The library view could not be saved. Check the SD card.",
    "No favorites yet. Press R3 on a game to add it.",
    "This collection is empty. Press L3 on a game in another view and choose Collections.",
    "No game in this view matches the store filter.",
    "On",
    "Off",
    "None",
};

// French uses the same word for these.
const std::set<std::string> kSameInFrench = {"Options", "Page", "Collections", "Collections..."};

bool KeepsPlaceholder(const std::string& english, const std::string& translated)
{
    return (english.find("{0}") == std::string::npos) == (translated.find("{0}") == std::string::npos);
}

} // namespace

int main()
{
    const auto& languages = opennow::InterfaceLanguageOptions();
    assert(languages.size() == 8);

    std::set<std::string> codes;
    for (const auto& language : languages)
    {
        assert(!language.code.empty());
        assert(!language.label.empty());
        assert(codes.insert(language.code).second);

        opennow::SetInterfaceLanguage(language.code);
        assert(opennow::GetInterfaceLanguage() == language.code);
        assert(!opennow::Tr("Settings").empty());
        assert(!opennow::Tr("Store").empty());
        assert(!opennow::Tr("Library").empty());
        assert(!opennow::Tr("Language").empty());
        for (const auto& text : kCollectionTexts)
        {
            const std::string translated = opennow::Tr(text);
            const bool same = language.code == "en" ||
                (language.code == "fr" && kSameInFrench.contains(text));
            assert((translated == text) == same);
            assert(KeepsPlaceholder(text, translated));
        }
    }

    opennow::SetInterfaceLanguage("unsupported");
    assert(opennow::GetInterfaceLanguage() == "en");
    assert(opennow::Tr("Untranslated technical message") ==
           "Untranslated technical message");
    return 0;
}
