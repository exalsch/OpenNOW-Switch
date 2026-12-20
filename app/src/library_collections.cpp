#include "library_collections.hpp"

#include "app_paths.hpp"
#include "atomic_file_replace.hpp"

#include <jansson.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <unordered_set>

namespace opennow::library
{
namespace
{

using JsonPtr = std::unique_ptr<json_t, decltype(&json_decref)>;

constexpr json_int_t kSchemaVersion = 1;

// Covers loads too: on FAT a replace leaves a moment without the main file.
std::mutex file_mutex;

enum class ReadResult
{
    Ok,
    Missing,
    Failed,
};

struct Document
{
    JsonPtr root {nullptr, &json_decref};
    bool from_backup = false;
    bool main_unreadable = false;
};

ReadResult ReadFile(const std::string& path, std::string& body)
{
    body.clear();
    errno = 0;
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (!file)
        return errno == ENOENT ? ReadResult::Missing : ReadResult::Failed;

    char buffer[4096];
    std::size_t count = 0;
    while ((count = std::fread(buffer, 1, sizeof(buffer), file)) > 0)
        body.append(buffer, count);
    const bool failed = std::ferror(file) != 0;
    std::fclose(file);
    return failed ? ReadResult::Failed : ReadResult::Ok;
}

Document LoadDocument(const std::string& path)
{
    Document document;
    for (const bool backup : {false, true})
    {
        std::string body;
        const ReadResult result = ReadFile(backup ? path + ".bak" : path, body);
        if (!backup)
            document.main_unreadable = result == ReadResult::Failed;
        if (result != ReadResult::Ok)
            continue;

        json_error_t error {};
        document.root.reset(json_loadb(body.data(), body.size(), 0, &error));
        if (json_is_object(document.root.get()))
        {
            document.from_backup = backup;
            return document;
        }
        document.root.reset();
    }
    return document;
}

std::string StringField(json_t* object, const char* key, const std::string& fallback = {})
{
    // The getters of Jansson accept null and other types and return null.
    json_t* value = json_object_get(object, key);
    if (!json_is_string(value) || json_string_length(value) == 0)
        return fallback;
    return json_string_value(value);
}

std::vector<std::string> IdList(json_t* array)
{
    std::vector<std::string> ids;
    std::unordered_set<std::string> seen;
    std::size_t index = 0;
    json_t* value = nullptr;
    json_array_foreach(array, index, value)
    {
        if (!json_is_string(value) || json_string_length(value) == 0)
            continue;
        std::string id = json_string_value(value);
        if (seen.insert(id).second)
            ids.push_back(std::move(id));
    }
    return ids;
}

bool HasCollection(const std::vector<Collection>& collections, const std::string& id)
{
    return std::any_of(collections.begin(), collections.end(),
        [&id](const Collection& collection) { return collection.id == id; });
}

bool IsBuiltInView(const std::string& id)
{
    return id == "all" || id == "favorites";
}

bool Set(json_t* object, const char* key, json_t* value)
{
    // Takes the reference and fails for a null value, for example for a string
    // that is not valid UTF-8.
    return json_object_set_new(object, key, value) == 0;
}

bool SetString(json_t* object, const char* key, const std::string& value)
{
    return Set(object, key, json_string(value.c_str()));
}

bool SetIds(json_t* object, const char* key, const std::vector<std::string>& ids)
{
    JsonPtr array(json_array(), &json_decref);
    for (const std::string& id : ids)
        if (json_array_append_new(array.get(), json_string(id.c_str())) != 0)
            return false;
    return Set(object, key, array.release());
}

// Returns the object under the key and replaces a missing or wrong value.
json_t* ObjectField(json_t* parent, const char* key)
{
    json_t* value = json_object_get(parent, key);
    if (json_is_object(value))
        return value;
    return Set(parent, key, json_object()) ? json_object_get(parent, key) : nullptr;
}

bool SetCollections(json_t* user, const std::vector<Collection>& collections)
{
    json_t* stored = json_object_get(user, "collections");
    JsonPtr array(json_array(), &json_decref);
    for (const Collection& collection : collections)
    {
        // Start from the stored object of the same id to keep unknown fields.
        JsonPtr item(nullptr, &json_decref);
        std::size_t index = 0;
        json_t* candidate = nullptr;
        json_array_foreach(stored, index, candidate)
        {
            if (StringField(candidate, "id") == collection.id)
            {
                item.reset(json_copy(candidate));
                break;
            }
        }
        if (!item)
            item.reset(json_object());

        if (!SetString(item.get(), "id", collection.id) ||
            !SetString(item.get(), "name", collection.name) ||
            !SetIds(item.get(), "games", collection.games) ||
            json_array_append_new(array.get(), item.release()) != 0)
            return false;
    }
    return Set(user, "collections", array.release());
}

bool SetUser(json_t* root, const std::string& user_id, const UserLibrary& value)
{
    if (!json_is_integer(json_object_get(root, "schema_version")) &&
        !Set(root, "schema_version", json_integer(kSchemaVersion)))
        return false;

    json_t* user = ObjectField(ObjectField(root, "users"), user_id.c_str());
    json_t* view = ObjectField(user, "view");
    return view && SetIds(user, "favorites", value.favorites) &&
        SetCollections(user, value.collections) &&
        SetString(view, "sort", value.view.sort) &&
        SetString(view, "store_filter", value.view.store_filter) &&
        SetString(view, "active", value.view.active);
}

bool WriteFile(const std::string& path, const std::string& body)
{
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (!file)
        return false;
    const bool written = std::fwrite(body.data(), 1, body.size(), file) == body.size();
    const bool closed = std::fclose(file) == 0;
    if (!written || !closed)
        std::remove(path.c_str());
    return written && closed;
}

} // namespace

std::string CollectionsPath()
{
    return AppHomePath() + "/library_collections.json";
}

UserLibrary LoadUserLibrary(const std::string& path, const std::string& user_id)
{
    UserLibrary library;
    if (user_id.empty())
        return library;

    const std::lock_guard<std::mutex> lock(file_mutex);
    const Document document = LoadDocument(path);
    json_t* user = json_object_get(json_object_get(document.root.get(), "users"), user_id.c_str());

    library.favorites = IdList(json_object_get(user, "favorites"));

    std::size_t index = 0;
    json_t* item = nullptr;
    json_array_foreach(json_object_get(user, "collections"), index, item)
    {
        Collection collection;
        collection.id = StringField(item, "id");
        collection.name = StringField(item, "name");
        if (collection.id.empty() || collection.name.empty() || IsBuiltInView(collection.id) ||
            HasCollection(library.collections, collection.id))
            continue;
        collection.games = IdList(json_object_get(item, "games"));
        library.collections.push_back(std::move(collection));
    }

    json_t* view = json_object_get(user, "view");
    library.view.sort = StringField(view, "sort", library.view.sort);
    library.view.store_filter = StringField(view, "store_filter", library.view.store_filter);
    const std::string active = StringField(view, "active", library.view.active);
    if (IsBuiltInView(active) || HasCollection(library.collections, active))
        library.view.active = active;
    return library;
}

bool SaveUserLibrary(const std::string& path, const std::string& user_id, const UserLibrary& value)
{
    if (user_id.empty())
        return false;

    const std::lock_guard<std::mutex> lock(file_mutex);
    Document document = LoadDocument(path);
    // The file can hold other users, so do not replace what cannot be read.
    if (document.main_unreadable)
        return false;
    if (!document.root)
        document.root.reset(json_object());
    if (!SetUser(document.root.get(), user_id, value))
        return false;

    const std::unique_ptr<char, decltype(&std::free)> body(
        json_dumps(document.root.get(), JSON_INDENT(2)), &std::free);
    const std::string temporary = path + ".tmp";
    if (!body || !WriteFile(temporary, body.get()))
        return false;

    if (document.from_backup)
    {
        // ReplaceWithTemporaryFile removes the backup first. Make the only good
        // copy the main file again, so that a failure there cannot lose it.
        std::remove(path.c_str());
        if (std::rename((path + ".bak").c_str(), path.c_str()) != 0)
        {
            std::remove(temporary.c_str());
            return false;
        }
    }
    return storage::ReplaceWithTemporaryFile(temporary, path);
}

} // namespace opennow::library
