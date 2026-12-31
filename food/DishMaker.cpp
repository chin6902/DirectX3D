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
// Too much of the same
static const int kRiskySame = 3;
static const int kTooMuchSame = 4;

// One taste, added up from the seasonings only
static const int kRiskyTaste = 9;
static const int kTooMuchTaste = 12;

static const int kStrongTaste = 3;      // from here on a taste counts as strong. All four strong = too much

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

RiskResult CheckRisk(const vector<Ingredient>& items)
{
    RiskResult r;
    auto raise = [&r](Risk risk, const string& reason)
    {
        if (risk > r.risk)
        {
            r.risk = risk;
            r.reason = reason;
        }
    };

    Taste seasoning;
    bool special = false;
    for (const Ingredient& item : items)
    {
        special = special || item.rarity != kRarity_Common;
        if (item.role != kRole_Seasoning)
        {
            continue;       // a lot of the same main is only a big portion
        }
        for (int k = 0; k < TASTE_COUNT; k++)
        {
            seasoning.value[k] += item.taste.value[k];
        }

        const int same = (int)count_if(items.begin(), items.end(), [&item](const Ingredient& other) { return other.name == item.name; });
        const string text = to_string(same) + " x " + item.name;
        if (same >= kTooMuchSame)
        {
            return { kRisk_TooMuch, text };     // nothing can save this
        }
        if (same >= kRiskySame)
        {
            raise(kRisk_Risky, text);
        }
    }

    const Taste sum = SumTaste(items);
    int strong = 0;
    for (int k = 0; k < TASTE_COUNT; k++)
    {
        strong += (sum.value[k] >= kStrongTaste) ? 1 : 0;
        if (seasoning.value[k] >= kRiskyTaste)
        {
            raise(seasoning.value[k] >= kTooMuchTaste ? kRisk_TooMuch : kRisk_Risky, string("very ") + TasteName(k));
        }
    }
    if (strong == TASTE_COUNT)
    {
        raise(kRisk_TooMuch, "every taste at once");
    }

    // Something special holds the dish together: one step safer
    if (special && r.risk > kRisk_Safe)
    {
        r.risk = static_cast<Risk>(r.risk - 1);
    }
    if (r.risk == kRisk_Safe)
    {
        r.reason.clear();
    }
    return r;
}

static void MakeBad(FoodData& food, int look, const string& name, const string& reason)
{
    food.bad = true;
    food.badLook = look;
    food.name = name;
    food.nameJa.clear();
    food.reason = reason;
    food.sweet = food.salty = food.sour = food.spicy = 0;
}

void BurnDish(FoodData& food)
{
    MakeBad(food, 0, kBadDishes[0], "Too risky for that cooking.");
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

    const RiskResult r = CheckRisk(items);
    food.risky = (r.risk == kRisk_Risky);
    food.bad = false;
    if (r.risk == kRisk_TooMuch)
    {
        const int count = sizeof(kBadDishes) / sizeof(kBadDishes[0]);
        const int look = HashString(food.recipe) % count;

        // "4 x Salt" -> "Salt Mountain"
        const size_t x = r.reason.find(" x ");
        const string name = (x != string::npos) ? r.reason.substr(x + 3) + " Mountain" : kBadDishes[look];
        MakeBad(food, look, name, "Too much: " + r.reason + ".");
    }
}

// Looks random, but the same recipe always gets the same: 5 to 9
static int OfflineHarmony(const vector<Ingredient>& items)
{
    return 5 + (HashString(RecipeKey(items)) >> 4) % 5;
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
    FinishDish(food, items);
    food.source = FoodSource::Fallback;
    return food;
}
