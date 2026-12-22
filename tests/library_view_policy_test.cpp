#include "library_view_policy.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace
{

using namespace opennow::library;
using Ids = std::vector<std::string>;

int failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

std::string Wide(int count)
{
    std::string text;
    for (int i = 0; i < count; ++i)
        text += "\xe5\x8d\x94";
    return text;
}

void TestNames()
{
    Check(TrimName("  Co-op  ") == "Co-op", "spaces around a name are trimmed");
    Check(TrimName("\t Two words\r\n") == "Two words", "inner spaces stay");
    Check(TrimName("\xe3\x80\x80\xe5\x8d\x94\xe3\x80\x80") == "\xe5\x8d\x94", "wide spaces are trimmed");
    Check(TrimName(" \xe3\x80\x80 ").empty() && TrimName("").empty(), "a blank name becomes empty");
    Check(TrimName("\xe5\x8d\x80") == "\xe5\x8d\x80", "a wide character is not cut");

    UserLibrary library;
    Check(ValidateName(library, "   ") == NameError::Empty, "a blank name is empty");
    Check(ValidateName(library, Wide(24)) == NameError::None, "24 wide characters are valid");
    Check(ValidateName(library, Wide(25)) == NameError::TooLong, "25 wide characters are too long");
    Check(ValidateName(library, "  " + Wide(24) + "  ") == NameError::None, "the limit ignores outer spaces");

    const std::string id = CreateCollection(library, " Co-op ");
    Check(id == "c1" && library.collections.size() == 1 && library.collections[0].name == "Co-op",
          "a new collection has a trimmed name");
    Check(ValidateName(library, "co-OP") == NameError::Duplicate, "names ignore the case");
    Check(ValidateName(library, " co-OP ") == NameError::Duplicate, "duplicates ignore outer spaces");
    Check(ValidateName(library, "co-OP", id) == NameError::None, "a rename can change the case");
    Check(CreateCollection(library, "CO-OP").empty() && CreateCollection(library, " ").empty() &&
              CreateCollection(library, Wide(25)).empty() && library.collections.size() == 1,
          "an invalid name creates nothing");

    Check(RenameCollection(library, id, " CO-op "), "a rename to another case succeeds");
    Check(library.collections[0].name == "CO-op", "a rename trims the name");
    const std::string other = CreateCollection(library, "Other");
    Check(!RenameCollection(library, other, "co-op") && !RenameCollection(library, other, "") &&
              !RenameCollection(library, "c99", "New"),
          "an invalid rename fails");
    Check(library.collections[0].name == "CO-op" && library.collections[1].name == "Other",
          "an invalid rename changes nothing");
}

void TestLimit()
{
    UserLibrary library;
    for (std::size_t i = 1; i <= kMaxCollections; ++i)
        Check(CreateCollection(library, "Name " + std::to_string(i)) == "c" + std::to_string(i),
              "32 collections can be created");
    Check(ValidateName(library, "One more") == NameError::LimitReached, "collection 33 reaches the limit");
    Check(ValidateName(library, "") == NameError::LimitReached, "the limit is known before a name is typed");
    Check(CreateCollection(library, "One more").empty() && library.collections.size() == kMaxCollections,
          "collection 33 is not created");
    Check(RenameCollection(library, "c5", "Renamed"), "a rename works at the limit");
    Check(ValidateName(library, "Name 6", "c5") == NameError::Duplicate, "a rename still finds duplicates");
}

void TestIds()
{
    UserLibrary library;
    CreateCollection(library, "One");
    CreateCollection(library, "Two");
    CreateCollection(library, "Three");
    Check(DeleteCollection(library, "c1") && DeleteCollection(library, "c2"), "a delete succeeds");
    Check(CreateCollection(library, "Four") == "c4", "a deleted lower id is not used again");
    Check(!DeleteCollection(library, "c1"), "a second delete fails");

    library.collections.push_back({"custom", "Custom", {}});
    library.collections.push_back({"c", "Letter", {}});
    library.collections.push_back({"c12x", "Suffix", {}});
    library.collections.push_back({"c99999999999999999999999999", "Huge", {}});
    Check(CreateCollection(library, "Five") == "c5", "ids of another form do not count");
}

void TestMembership()
{
    UserLibrary library;
    library.favorites = {"gone", "g1"};
    Check(IsFavorite(library, "g1") && !IsFavorite(library, "g2"), "favorites are found");
    Check(ToggleFavorite(library, "g2") && IsFavorite(library, "g2"), "a toggle adds a favorite");
    Check(!ToggleFavorite(library, "g1") && !IsFavorite(library, "g1"), "a toggle removes a favorite");
    Check(library.favorites == Ids({"gone", "g2"}), "a stale game id stays and the order stays");
    Check(!ToggleFavorite(library, "") && library.favorites.size() == 2, "an empty game id is ignored");

    UserLibrary aliased;
    aliased.favorites = {"a", "b", "c"};
    ToggleFavorite(aliased, aliased.favorites[0]);
    Check(aliased.favorites == Ids({"b", "c"}), "a toggle accepts an element of the list");
    CreateCollection(aliased, "Active");
    aliased.view.active = "c1";
    Check(DeleteCollection(aliased, aliased.view.active) && aliased.view.active == "all",
          "a delete accepts the active view itself");

    const std::string id = CreateCollection(library, "Co-op");
    Check(ToggleInCollection(library, id, "g1"), "a toggle adds a game");
    Check(ToggleInCollection(library, id, "g2"), "a toggle adds a second game");
    Check(!ToggleInCollection(library, id, "g1"), "a toggle removes a game");
    Check(FindCollection(library, id)->games == Ids({"g2"}), "only the toggled game changes");
    Check(!ToggleInCollection(library, "c99", "g1") && !ToggleInCollection(library, id, ""),
          "an unknown collection or an empty game id is ignored");
    Check(!FindCollection(library, "c99") && !FindCollection(library, "all"), "an unknown id finds nothing");
}

void TestViews()
{
    UserLibrary library;
    Check(ViewIds(library) == Ids({"all", "favorites"}), "the built-in views always exist");
    Check(NextView(library, "all") == "favorites" && NextView(library, "favorites") == "all",
          "two views wrap");

    CreateCollection(library, "Zulu");
    CreateCollection(library, "Alpha");
    Check(ViewIds(library) == Ids({"all", "favorites", "c1", "c2"}), "collections keep the creation order");
    Check(NextView(library, "favorites") == "c1" && NextView(library, "c1") == "c2" &&
              NextView(library, "c2") == "all",
          "the last collection wraps to all");
    Check(NextView(library, "c99") == "all" && NextView(library, "") == "all", "an unknown view gives all");

    ToggleFavorite(library, "g1");
    ToggleInCollection(library, "c1", "g2");
    Check(InView(library, "all", "g3"), "all holds each game");
    Check(InView(library, "favorites", "g1") && !InView(library, "favorites", "g2"), "favorites filter");
    Check(InView(library, "c1", "g2") && !InView(library, "c1", "g1") && !InView(library, "c2", "g2"),
          "collections filter");
    Check(!InView(library, "c99", "g1"), "an unknown collection holds no game");

    ToggleInCollection(library, "c1", "g1");
    library.view.active = "c2";
    Check(DeleteCollection(library, "c1") && library.view.active == "c2",
          "deleting another collection keeps the view");
    Check(DeleteCollection(library, "c2") && library.view.active == "all",
          "deleting the active collection gives all");
    Check(library.favorites == Ids({"g1"}), "a delete keeps the favorites");
}

void TestPinning()
{
    std::vector<std::size_t> indices {4, 1, 3, 0, 2};
    PinFavorites(indices, [](std::size_t index) { return index == 3 || index == 2 || index == 1; });
    Check(indices == std::vector<std::size_t>({1, 3, 2, 4, 0}), "both groups keep their order");
    PinFavorites(indices, [](std::size_t) { return false; });
    Check(indices == std::vector<std::size_t>({1, 3, 2, 4, 0}), "no favorites change nothing");
    std::vector<std::size_t> empty;
    PinFavorites(empty, [](std::size_t) { return true; });
    Check(empty.empty(), "an empty list stays empty");
}

void TestFocus()
{
    Check(FocusAfterRemoval(3, 10) == 3u, "the next row gets the focus");
    Check(FocusAfterRemoval(9, 9) == 8u, "the last row gives the previous row");
    Check(FocusAfterRemoval(14, 2) == 1u, "a shorter page gives its last row");
    Check(FocusAfterRemoval(0, 1) == 0u, "the first row stays valid");
    Check(FocusAfterRemoval(0, 0) == std::nullopt, "an empty page has no row");
}

void TestKeptGame()
{
    const Ids page({"a", "b", "c", "d"});
    Check(KeptGame(page, {"c", "a", "b", "d"}, "c", false) == "c", "a game that moved on its page stays");
    Check(KeptGame(page, {"a", "c", "d", "e"}, "b", false) == "c", "the next row takes the focus");
    Check(KeptGame(page, {"z", "a", "b", "d"}, "c", false) == "d",
          "a row that came in above does not move the focus up");
    Check(KeptGame(page, {"a", "b", "c"}, "d", false) == "c", "the last row gives the previous row");
    Check(KeptGame(page, {"x", "y", "z"}, "b", false) == "y", "a new page keeps the row");
    Check(KeptGame({"p"}, page, "p", true) == "d", "a page that is gone gives the row before it");
    Check(KeptGame(page, page, "unknown", false) == "a", "an unknown game gives the first row");
    Check(KeptGame({"p"}, {}, "p", false).empty(), "an empty page has no game");
}

}

int main()
{
    TestNames();
    TestLimit();
    TestIds();
    TestMembership();
    TestViews();
    TestPinning();
    TestFocus();
    TestKeptGame();
    return failures == 0 ? 0 : 1;
}
