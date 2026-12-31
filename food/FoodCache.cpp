#include "FoodCache.h"
#include <fstream>
#include <filesystem>

static const int kCacheVersion = 16;

void FoodCache::Load(const string& path)
{
    m_path = path;
    m_foods.clear();
    m_aliases.clear();

    ifstream file(path);
    if (!file)
    {
        return;
    }

    try
    {
        json root = json::parse(file);
        if (!root.is_object() || root.value("version", 0) != kCacheVersion || !root.contains("foods") || !root.contains("aliases"))
        {
            return;     // old format: start empty, the AI will be asked again
        }
        for (auto& [key, value] : root["foods"].items())
        {
            FoodData food;
            if (FoodFromJson(value, food))
            {
                m_foods[key] = food;
            }
        }

        for (auto& [key, value] : root["aliases"].items())
        {
            if (!value.is_object())
            {
                continue;
            }

            Alias alias;
            alias.id = value.value("id", "");
            alias.name = value.value("name", "");
            if (m_foods.count(alias.id) > 0)
            {
                m_aliases[key] = alias;
            }
        }
    }
    catch (const json::exception&)
    {
        // Broken file
        // Start empty instead of crashing the game.
        m_foods.clear();
        m_aliases.clear();
    }
}

bool FoodCache::Find(const string& key, FoodData& out) const
{
    auto a = m_aliases.find(key);
    if (a == m_aliases.end())
    {
        return false;
    }

    auto f = m_foods.find(a->second.id);
    if (f == m_foods.end())
    {
        return false;
    }

    out = f->second;
    out.name = a->second.name;
    out.source = FoodSource::Cache;

    return true;
}

void FoodCache::Add(const string& key, const FoodData& food)
{
    string id = food.canonical.empty() ? key : food.canonical;

    auto it = m_foods.find(id);
    if (it == m_foods.end() || !it->second.isFood)
    {
        m_foods[id] = food;
    }

    m_aliases[key] = { id, food.name };

    Save();
}

void FoodCache::AddRecipe(const string& key, const FoodData& food)
{
    m_foods[key] = food;
    m_aliases[key] = { key, food.name };
    Save();
}

void FoodCache::Save() const
{
    json root;
    root["version"] = kCacheVersion;
    root["aliases"] = json::object();
    root["foods"] = json::object();

    for (auto& [key, alias] : m_aliases)
    {
        root["aliases"][key] = { { "id", alias.id },{ "name", alias.name } };
    }

    for (auto& [key, food] : m_foods)
    {
        root["foods"][key] = FoodToJson(food);
    }

    string text;
    try
    {
        text = root.dump(2);
    }
    catch (const json::exception&)
    {
        return;
    };

    string tempPath = m_path + ".tmp";
    {
        ofstream file(tempPath);
        file << text;
    }
    std::error_code ec;
    filesystem::rename(tempPath, m_path, ec);
}
