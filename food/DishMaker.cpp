/*============================================================================
Contents   :  [dishmaker.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/26
-----------------------------------------------------------------------------

============================================================================*/
#include "DishMaker.h"
#include "FoodFallback.h"       

#include <algorithm>

// The stronger the dish, the better its ingredients must fit together
struct HarmonyRow
{
    int maxTotal;
    int needed;
};
static const HarmonyRow kHarmony[] =
{
    { 6, 3 },
    { 12, 5 },
    { 18, 7 },
    { 99, 8 },
};

// What comes out when it can't be eaten
static const char* const kBadDishes[] =
{
    "Burnt lump",
    "Purple poison stew",
    "Crying slime",
};

// How a dish is called when the AI can't name it
struct MethodName
{
    const char* method;
    const char* before;
    const char* after;
};
static const MethodName kMethodNames[] =
{
    { "fry",   "Fried ",   "" },
    { "boil",  "Boiled ",  "" },
    { "stew",  "",         " stew" },
    { "grill", "Grilled ", "" },
    { "bake",  "Baked ",   "" },
    { "raw",   "Fresh ",   " salad" },
};

string RecipeKey(const vector<Ingredient>& items)
{
    vector<string> names;
    for (const Ingredient& item : items)
    {
        names.push_back(NormalizeKey(item.name));
    }
    sort(names.begin(), names.end());

    string key = "recipe:";
    for (size_t i = 0; i < names.size(); i++)
    {
        key += (i > 0 ? "+" : "") + names[i];
    }
    return key;
}

string RecipeNames(const vector<Ingredient>& items)
{
    string text;
    for (size_t i = 0; i < items.size(); i++)
    {
        text += (i > 0 ? ", " : "") + items[i].name;
    }
    return text;
}

Taste SumTaste(const vector<Ingredient>& items)
{
    Taste sum;
    for (const Ingredient& item : items)
    {
        for (int k = 0; k < TASTE_COUNT; k++)
        {
            sum.value[k] = min(sum.value[k] + item.taste.value[k], 10);
        }
    }
    return sum;
}

int HarmonyNeeded(int totalTaste)
{
    for (const HarmonyRow& row : kHarmony)
    {
        if (totalTaste <= row.maxTotal)
        {
            return row.needed;
        }
    }
    return 10;
}

void FinishDish(FoodData& food, const vector<Ingredient>& items)
{
    const Taste sum = SumTaste(items);
    food.kind = "dish";
    food.recipe = RecipeKey(items);
    food.sweet = sum.value[TASTE_SWEET];
    food.salty = sum.value[TASTE_SALTY];
    food.sour = sum.value[TASTE_SOUR];
    food.spicy = sum.value[TASTE_SPICY];

    food.ingredients.clear();
    food.icons.clear();
    for (const Ingredient& item : items)
    {
        if (!item.tag.empty())
        {
            food.ingredients.push_back(item.tag);       // SanitizeFood removes doubles
        }
        food.icons.push_back(item.icon);
    }
    SanitizeFood(food);

    // One ingredient alone always fits with itself
    food.bad = items.size() > 1 && food.harmony < HarmonyNeeded(TasteTotal(sum));
    if (food.bad)
    {
        const int count = sizeof(kBadDishes) / sizeof(kBadDishes[0]);
        food.badLook = HashString(food.recipe) % count;
        food.name = kBadDishes[food.badLook];
        food.nameJa.clear();
        food.sweet = food.salty = food.sour = food.spicy = 0;
    }
}

static int OfflineHarmony(const vector<Ingredient>& items)
{
    const Taste sum = SumTaste(items);
    int kinds = 0;
    for (int v : sum.value)
    {
        kinds += (v >= 2) ? 1 : 0;
    }
    return max(9 - 2 * max(kinds - 2, 0) - max((int)items.size() - 3, 0), 0);
}

FoodData MakeOfflineDish(const vector<Ingredient>& items)
{
    // The dish is named after its first main
    string mainName = "Mystery";
    for (const Ingredient& item : items)
    {
        if (item.role == kRole_Main)
        {
            mainName = item.name;
            break;
        }
    }

    // Looks random, but the same recipe always gets the same method
    const int count = sizeof(kMethodNames) / sizeof(kMethodNames[0]);
    const MethodName& m = kMethodNames[(HashString(RecipeKey(items)) >> 8) % count];

    FoodData food;
    food.name = string(m.before) + mainName + m.after;
    food.cookMethod = m.method;
    food.harmony = OfflineHarmony(items);
    food.reason = "too many tastes in one pot";
    FinishDish(food, items);
    food.source = FoodSource::Fallback;
    return food;
}
