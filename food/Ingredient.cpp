/*============================================================================
Contents   :  [Ingredient.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#include "Ingredient.h"

#include <algorithm>

static const int kMainEvery = 3;    // at least every 3rd drop is a main
static const int kHelpEvery = 3;    // at least every 3rd drop has a taste the order needs

struct RarityRow
{
    int budget;     // the 4 tastes together are never more than this
    int weight;     // chance in percent
};
static const RarityRow kRarities[kRarity_Max] =
{
    { 3, 70 },      // common
    { 5, 25 },      // rare
    { 7,  5 },      // legendary
};

// The icon number is the row number: row 0 is the first picture in ingredients.png.
static const Ingredient kIngredients[] =
{
    // name             role              rarity              sweet salty sour spicy  tag         icon
    { "Chicken",        kRole_Main,       kRarity_Common,{ { 0, 1, 0, 0 } },     "chicken",   0 },
    { "Beef",           kRole_Main,       kRarity_Common,{ { 0, 1, 0, 0 } },     "beef",      1 },
    { "Pork",           kRole_Main,       kRarity_Common,{ { 1, 0, 0, 0 } },     "pork",      2 },
    { "Fish",           kRole_Main,       kRarity_Common,{ { 0, 2, 0, 0 } },     "seafood",   3 },
    { "Shrimp",         kRole_Main,       kRarity_Common,{ { 1, 1, 0, 0 } },     "seafood",   4 },
    { "Egg",            kRole_Main,       kRarity_Common,{ { 0, 1, 0, 0 } },     "egg",       5 },
    { "Tofu",           kRole_Main,       kRarity_Common,{ { 0, 1, 0, 0 } },     "tofu",      6 },
    { "Noodles",        kRole_Main,       kRarity_Common,{ { 0, 1, 0, 0 } },     "noodles",   7 },
    { "Rice",           kRole_Main,       kRarity_Common,{ { 1, 0, 0, 0 } },     "rice",      8 },
    { "Tomato",         kRole_Main,       kRarity_Common,{ { 1, 0, 2, 0 } },     "tomato",    9 },
    { "Potato",         kRole_Main,       kRarity_Common,{ { 1, 0, 0, 0 } },     "potato",   10 },

    { "Salt",           kRole_Seasoning,  kRarity_Common,{ { 0, 3, 0, 0 } },     "",         11 },
    { "Soy sauce",      kRole_Seasoning,  kRarity_Common,{ { 0, 3, 0, 0 } },     "",         12 },
    { "Sugar",          kRole_Seasoning,  kRarity_Common,{ { 3, 0, 0, 0 } },     "",         13 },
    { "Honey",          kRole_Seasoning,  kRarity_Common,{ { 3, 0, 0, 0 } },     "",         14 },
    { "Lemon",          kRole_Seasoning,  kRarity_Common,{ { 0, 0, 3, 0 } },     "fruit",    15 },
    { "Vinegar",        kRole_Seasoning,  kRarity_Common,{ { 0, 0, 3, 0 } },     "",         16 },
    { "Chili",          kRole_Seasoning,  kRarity_Common,{ { 0, 0, 0, 3 } },     "chili",    17 },
    { "Garlic",         kRole_Seasoning,  kRarity_Common,{ { 0, 1, 0, 1 } },     "garlic",   18 },
    { "Wasabi",         kRole_Seasoning,  kRarity_Common,{ { 0, 0, 0, 3 } },     "",         19 },

    { "Durian",         kRole_Main,       kRarity_Rare,{ { 5, 0, 0, 0 } },     "fruit",    20 },
    { "Kraken leg",     kRole_Main,       kRarity_Rare,{ { 0, 4, 1, 0 } },     "seafood",  21 },
    { "Mandrake",       kRole_Main,       kRarity_Rare,{ { 0, 0, 3, 2 } },     "vegetable",22 },
    { "Umeboshi",       kRole_Seasoning,  kRarity_Rare,{ { 0, 2, 3, 0 } },     "fruit",    23 },
    { "Sage herb",      kRole_Seasoning,  kRarity_Rare,{ { 0, 0, 2, 2 } },     "",         24 },
    { "Ghost pepper",   kRole_Seasoning,  kRarity_Rare,{ { 0, 0, 0, 5 } },     "chili",    25 },
    { "Moon honey",     kRole_Seasoning,  kRarity_Rare,{ { 5, 0, 0, 0 } },     "",         26 },
    { "Mermaid salt",   kRole_Seasoning,  kRarity_Rare,{ { 0, 5, 0, 0 } },     "",         27 },

    { "Dragon meat",    kRole_Main,       kRarity_Legendary,{ { 0, 2, 0, 5 } },     "meat",     28 },
    { "Kirin meat",     kRole_Main,       kRarity_Legendary,{ { 4, 3, 0, 0 } },     "meat",     29 },
    { "Phoenix egg",    kRole_Main,       kRarity_Legendary,{ { 3, 0, 0, 4 } },     "egg",      30 },
    { "Thunder ginger", kRole_Seasoning,  kRarity_Legendary,{ { 0, 0, 3, 4 } },     "",         31 },
};

static const int kIngredientCount = sizeof(kIngredients) / sizeof(kIngredients[0]);

static const char* const kMainTags[] =
{
    "egg", "cheese", "rice", "noodles", "bread", "pork", "beef", "chicken",
    "seafood", "tofu", "tomato", "potato", "meat", "vegetable",
};

int IngredientCount()
{
	return kIngredientCount;
}

const Ingredient& GetIngredient(int index)
{
	return kIngredients[ClampInt(index, 0, kIngredientCount - 1)];
}

int FindIngredient(const string& name)
{
	const string key = NormalizeKey(name);
    for (int i = 0; i < kIngredientCount; i++)
    {
		if (NormalizeKey(kIngredients[i].name) == key)
		{
			return i;
		}
    }
    return -1;
}

int TasteTotal(const Taste& taste)
{
    int total = 0;
	for (int v : taste.value)
	{
		total += v;
	}
	return total;
}

int TasteBudget(Rarity rarity)
{
	return kRarities[rarity].budget;
}

bool HasMain(const vector<Ingredient>& items)
{
    for (const Ingredient& item : items)
    {
        if (item.role == kRole_Main)
        {
            return true;
        }
    }
    return false;
}

Ingredient IngredientFromFood(const FoodData& food)
{
	const int known = FindIngredient(food.canonical.empty() ? food.name : food.canonical);
    if (known >= 0)
    {
		return GetIngredient(known);
    }

    Ingredient item;
	item.name = food.name;
    item.rarity = kRarity_Rare;
    item.taste = TasteOf(food);
	item.icon = kIconMystery;
	for (const char* tag : kMainTags)
	{
		if (HasIngredient(food, tag))
		{
			item.role = kRole_Main;
		}
	}

    if(!food.ingredients.empty())
    {
        item.tag = food.ingredients.front();
    }

    while (TasteTotal(item.taste) > TasteBudget(item.rarity))
    {
		(*max_element(begin(item.taste.value), end(item.taste.value)))--;
    }

    return item;
}

static bool Helps(const Ingredient& item, const Taste& need)
{
    for (int k = 0; k < TASTE_COUNT; k++)
    {
        if (need.value[k] > 0 && item.taste.value[k] >= 2)
        {
            return true;
        }
    }
    return false;
}

static Rarity RollRarity(mt19937& random)
{
    int roll = uniform_int_distribution<int>(0, 99)(random);
    for (int r = 0; r < kRarity_Max; r++)
    {
        roll -= kRarities[r].weight;
        if (roll < 0)
        {
            return (Rarity)r;
        }
    }
    return kRarity_Common;
}

int PickDrop(DropDirector& director, const Taste& need, mt19937& random)
{
    const bool wantMain = director.sinceMain >= kMainEvery - 1;
    const bool wantHelp = !wantMain && director.sinceHelp >= kHelpEvery - 1;
    const Rarity rarity = RollRarity(random);

    // Every row that fits. If the rolled rarity has none, try again with common.
    vector<int> fits;
    for (int pass = 0; pass < 2 && fits.empty(); pass++)
    {
        const Rarity wanted = (pass == 0) ? rarity : kRarity_Common;
        for (int i = 0; i < kIngredientCount; i++)
        {
            const Ingredient& item = kIngredients[i];
            if (item.rarity == wanted && (!wantMain || item.role == kRole_Main) && (!wantHelp || Helps(item, need)))
            {
                fits.push_back(i);
            }
        }
    }
    const int pick = fits.empty() ? 0 : fits[uniform_int_distribution<int>(0, (int)fits.size() - 1)(random)];

    director.sinceMain = (kIngredients[pick].role == kRole_Main) ? 0 : director.sinceMain + 1;
    director.sinceHelp = Helps(kIngredients[pick], need) ? 0 : director.sinceHelp + 1;
    return pick;
}