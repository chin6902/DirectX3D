#pragma once
// ============================================================
// FoodCache
//
//   game start : Load()  file -> memory
//   new food   : Add()   memory + write file
//   lookup     : Find()  memory only (fast, no disk)
//
// Main thread only. The AI worker thread never touches this.
// ============================================================
#include <unordered_map>
#include "FoodData.h"

class FoodCache
{
public:
    void Load(const string& path);
    bool Find(const string& key, FoodData& out) const;
    void Add(const string& key, const FoodData& food);
    void AddRecipe(const string& key, const FoodData& food);
    size_t Count() const { return m_foods.size(); }
	size_t AliasCount() const { return m_aliases.size(); }

private:
    void Save() const;

    struct Alias
    {
        string id;
        string name;
    };

    string m_path;
    unordered_map<string, FoodData> m_foods;
    unordered_map<string, Alias> m_aliases;

};
