#include "app_paths.hpp"
#include "library_collections.hpp"

#include <jansson.h>

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

namespace
{

using opennow::library::Collection;
using opennow::library::LoadUserLibrary;
using opennow::library::SaveUserLibrary;
using opennow::library::UserLibrary;
using Ids = std::vector<std::string>;

std::string home;
std::string path;
int failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

void Write(const std::string& suffix, const std::string& body)
{
    std::ofstream file(path + suffix, std::ios::binary | std::ios::trunc);
    file << body;
    file.close();
    assert(file.good());
}

std::string Read(const std::string& suffix = {})
{
    std::ifstream file(path + suffix, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

void Reset()
{
    for (const char* suffix : {"", ".bak", ".tmp"})
        std::filesystem::remove_all(path + suffix);
}

bool IsDefault(const UserLibrary& value)
{
    return value.favorites.empty() && value.collections.empty() &&
        value.view.sort == "last_played" && value.view.store_filter == "all" &&
        value.view.active == "all";
}

UserLibrary Favorites(Ids ids)
{
    UserLibrary value;
    value.favorites = std::move(ids);
    return value;
}

void TestRoundTrip()
{
    Reset();
    Check(IsDefault(LoadUserLibrary(path, "a")), "a missing file gives the default value");
    Check(!std::filesystem::exists(path), "a load creates no file");

    UserLibrary value = Favorites({"g2", "g1"});
    value.collections = {{"c1", "Co-op", {"g1", "gone"}}, {"c3", "\xe5\x8d\x94\xe5\x8a\x9b \"x\"", {}}};
    value.view = {"title", "steam", "c3"};
    Check(SaveUserLibrary(path, "a", value), "a save succeeds");

    const UserLibrary loaded = LoadUserLibrary(path, "a");
    Check(loaded.favorites == Ids({"g2", "g1"}), "favorites keep their order");
    Check(loaded.collections.size() == 2, "both collections load");
    Check(loaded.collections.size() == 2 && loaded.collections[0].id == "c1" &&
              loaded.collections[0].name == "Co-op" &&
              loaded.collections[0].games == Ids({"g1", "gone"}),
          "a collection keeps id, name and games");
    Check(loaded.collections.size() == 2 && loaded.collections[1].id == "c3" &&
              loaded.collections[1].name == value.collections[1].name &&
              loaded.collections[1].games.empty(),
          "an empty collection with a wide name loads");
    Check(loaded.view.sort == "title" && loaded.view.store_filter == "steam" &&
              loaded.view.active == "c3",
          "the view loads");
    Check(!std::filesystem::exists(path + ".tmp"), "no temporary file stays");
    Check(Read().find("\"schema_version\": 1") != std::string::npos, "the file has a schema version");

    Check(SaveUserLibrary(path, "a", UserLibrary {}), "an empty value saves");
    Check(IsDefault(LoadUserLibrary(path, "a")), "an empty value clears the old one");
}

void TestLimits()
{
    Reset();
    std::string name;
    for (int i = 0; i < 24; ++i)
        name += "\xe5\x8d\x94";
    UserLibrary value;
    for (int i = 1; i <= 32; ++i)
        value.collections.push_back({"c" + std::to_string(i), name + std::to_string(i), {}});
    for (int i = 0; i < 3000; ++i)
        value.favorites.push_back("game-" + std::to_string(i));
    Check(SaveUserLibrary(path, "a", value), "a full library saves");
    const UserLibrary loaded = LoadUserLibrary(path, "a");
    Check(loaded.collections.size() == 32 && loaded.collections.back().name == name + "32",
          "32 collections with wide names load");
    Check(loaded.favorites == value.favorites, "a large favorites list loads");
}

void TestBackup()
{
    Reset();
    Check(SaveUserLibrary(path, "a", Favorites({"good"})), "seed for the backup");
    Check(SaveUserLibrary(path, "b", Favorites({"other"})), "second seed for the backup");
    const std::string good = Read();

    for (const std::string body : {"", "{", "[]", "null", "{} trailing"})
    {
        Reset();
        Write(".bak", good);
        Write("", body);
        Check(LoadUserLibrary(path, "a").favorites == Ids({"good"}),
              "a corrupt file loads the backup");
        Check(SaveUserLibrary(path, "a", Favorites({"new"})), "a save over a corrupt file succeeds");
        Check(LoadUserLibrary(path, "a").favorites == Ids({"new"}), "the new value loads");
        Check(LoadUserLibrary(path, "b").favorites == Ids({"other"}),
              "a save over a corrupt file starts from the backup");

        Reset();
        Write("", body);
        Check(IsDefault(LoadUserLibrary(path, "a")), "a corrupt file without backup gives the default");
        Check(SaveUserLibrary(path, "a", Favorites({"new"})) &&
                  LoadUserLibrary(path, "a").favorites == Ids({"new"}),
              "a save repairs a corrupt file without backup");
    }

    Reset();
    Write(".bak", good);
    Check(LoadUserLibrary(path, "b").favorites == Ids({"other"}), "a missing file loads the backup");
    Check(SaveUserLibrary(path, "a", Favorites({"new"})) &&
              LoadUserLibrary(path, "b").favorites == Ids({"other"}),
          "a save without the main file starts from the backup");

    Reset();
    Write("", good);
    Write(".bak", R"({"users":{"a":{"favorites":["stale"]}}})");
    Check(LoadUserLibrary(path, "a").favorites == Ids({"good"}), "a valid file wins over the backup");
}

void TestPreservation()
{
    Reset();
    Check(SaveUserLibrary(path, "a", Favorites({"a1"})), "user a saves");
    Check(SaveUserLibrary(path, "b", Favorites({"b1"})), "user b saves");
    Check(LoadUserLibrary(path, "a").favorites == Ids({"a1"}), "user b keeps user a");
    Check(LoadUserLibrary(path, "b").favorites == Ids({"b1"}), "user b loads");
    Check(IsDefault(LoadUserLibrary(path, "c")), "an unknown user gives the default value");

    Reset();
    Write("", R"({"schema_version":1,"root_extra":"r","users":{
        "a":{"user_extra":"u","favorites":["old"],
             "view":{"view_extra":"v","sort":"title"},
             "collections":[{"id":"c1","name":"One","games":[],"collection_extra":"one"},
                            {"id":"c2","name":"Two","games":[],"collection_extra":"two"}]},
        "b":{"other_extra":"o","favorites":"odd"}}})");
    UserLibrary value = LoadUserLibrary(path, "a");
    value.favorites = {"new"};
    value.collections.erase(value.collections.begin());
    value.collections[0].name = "Renamed";
    value.collections.push_back({"c3", "Three", {"g"}});
    Check(SaveUserLibrary(path, "a", value), "a save over unknown fields succeeds");

    json_error_t error {};
    json_t* root = json_load_file(path.c_str(), 0, &error);
    assert(root);
    const char* root_extra = nullptr;
    const char* user_extra = nullptr;
    const char* view_extra = nullptr;
    const char* collection_extra = nullptr;
    const char* collection_name = nullptr;
    const char* other_extra = nullptr;
    const char* other_favorites = nullptr;
    const int unpacked = json_unpack(root,
        "{s:s, s:{s:{s:s, s:{s:s}, s:[{s:s, s:s}, {}]}, s:{s:s, s:s}}}",
        "root_extra", &root_extra, "users",
        "a", "user_extra", &user_extra, "view", "view_extra", &view_extra,
        "collections", "collection_extra", &collection_extra, "name", &collection_name,
        "b", "other_extra", &other_extra, "favorites", &other_favorites);
    Check(unpacked == 0, "unknown fields survive at each level");
    if (unpacked == 0)
    {
        Check(std::string(root_extra) == "r", "the root field keeps its value");
        Check(std::string(user_extra) == "u", "the user field keeps its value");
        Check(std::string(view_extra) == "v", "the view field keeps its value");
        Check(std::string(collection_extra) == "two" && std::string(collection_name) == "Renamed",
              "a collection field follows the id and not the position");
        Check(std::string(other_extra) == "o" && std::string(other_favorites) == "odd",
              "the block of another user is not touched");
    }
    json_decref(root);
}

void TestWrongTypes()
{
    Reset();
    Write("", R"({"users":{"a":{
        "favorites":["g1",7,null,"","g2","g1"],
        "collections":[
            "text",
            {"name":"No id","games":["x"]},
            {"id":5,"name":"Number id"},
            {"id":"c9","games":["x"]},
            {"id":"all","name":"Reserved"},
            {"id":"favorites","name":"Reserved"},
            {"id":"c1","name":"Good","games":["g1",{},"g3","g1"]},
            {"id":"c1","name":"Same id","games":["x"]},
            {"id":"c2","name":"No games","games":"odd"}],
        "view":{"sort":3,"store_filter":"epic","active":"c2"}}}})");
    UserLibrary value = LoadUserLibrary(path, "a");
    Check(value.favorites == Ids({"g1", "g2"}), "bad and duplicate favorites are skipped");
    Check(value.collections.size() == 2 && value.collections[0].id == "c1" &&
              value.collections[0].name == "Good" &&
              value.collections[0].games == Ids({"g1", "g3"}) &&
              value.collections[1].id == "c2" && value.collections[1].games.empty(),
          "bad collections are skipped and valid siblings load");
    Check(value.view.sort == "last_played" && value.view.store_filter == "epic" &&
              value.view.active == "c2",
          "a bad view field gives its default only");

    Write("", R"({"users":{"a":{"favorites":"g1","collections":{},"view":{"active":"c4"}}}})");
    value = LoadUserLibrary(path, "a");
    Check(IsDefault(value), "bad lists give empty lists and a dead view gives all");

    Write("", R"({"users":{"a":{"favorites":["g1"],"collections":7,"view":[]}}})");
    value = LoadUserLibrary(path, "a");
    Check(value.favorites == Ids({"g1"}) && value.collections.empty() && value.view.active == "all",
          "valid favorites load beside bad siblings");

    for (const std::string body : {R"({"users":[]})", R"({"users":{"a":"odd"}})", "{}"})
    {
        Write("", body);
        Check(IsDefault(LoadUserLibrary(path, "a")), "a bad block gives the default value");
        Check(SaveUserLibrary(path, "a", Favorites({"new"})) &&
                  LoadUserLibrary(path, "a").favorites == Ids({"new"}),
              "a save replaces a bad block");
    }
}

void TestFailures()
{
    Reset();
    Check(SaveUserLibrary(path, "a", Favorites({"good"})), "seed for the failures");
    const std::string good = Read();

    Check(IsDefault(LoadUserLibrary(path, "")), "an empty user id loads the default");
    Check(!SaveUserLibrary(path, "", Favorites({"new"})), "an empty user id does not save");
    Check(!SaveUserLibrary(path, "a", Favorites({"new", "\xff"})), "invalid UTF-8 does not save");
    Check(!SaveUserLibrary(home + "/missing/library_collections.json", "a", UserLibrary {}),
          "a save into a missing directory returns false");

    std::filesystem::create_directory(path + ".tmp");
    Check(!SaveUserLibrary(path, "a", Favorites({"new"})), "a blocked temporary file returns false");
    Check(Read() == good, "a failed save keeps the stored data");
    std::filesystem::remove(path + ".tmp");

    // A failed write must also leave a recovered backup alone.
    Write(".bak", good);
    Write("", "{");
    std::filesystem::create_directory(path + ".tmp");
    Check(!SaveUserLibrary(path, "a", Favorites({"new"})), "a blocked save over a corrupt file fails");
    Check(Read(".bak") == good, "a failed save keeps the good backup");

    // The path exists but cannot be read: a save must not replace it.
    Reset();
    std::filesystem::create_directory(path);
    Check(IsDefault(LoadUserLibrary(path, "a")), "an unreadable file gives the default");
    Check(!SaveUserLibrary(path, "a", Favorites({"new"})), "an unreadable file is not replaced");
    Check(std::filesystem::is_directory(path), "the unreadable file stays");
}

void TestConcurrentSaves()
{
    Reset();
    std::vector<std::thread> workers;
    for (int i = 0; i < 8; ++i)
        workers.emplace_back([i] {
            const std::string user = "user-" + std::to_string(i);
            for (int round = 0; round < 10; ++round)
                SaveUserLibrary(path, user, Favorites({user}));
        });
    for (auto& worker : workers)
        worker.join();
    for (int i = 0; i < 8; ++i)
    {
        const std::string user = "user-" + std::to_string(i);
        Check(LoadUserLibrary(path, user).favorites == Ids({user}), "concurrent saves keep each user");
    }
}

}

namespace opennow
{

const std::string& AppHomePath()
{
    return home;
}

}

int main()
{
    std::string pattern =
        (std::filesystem::temp_directory_path() / "opennow-collections-XXXXXX").string();
    char* directory = mkdtemp(pattern.data());
    assert(directory);
    home = directory;
    path = opennow::library::CollectionsPath();
    Check(path == home + "/library_collections.json", "the file is in the app home");

    TestRoundTrip();
    TestLimits();
    TestBackup();
    TestPreservation();
    TestWrongTypes();
    TestFailures();
    TestConcurrentSaves();

    std::filesystem::remove_all(home);
    return failures == 0 ? 0 : 1;
}
