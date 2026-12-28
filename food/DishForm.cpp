/*============================================================================
Contents   :  [DishForm.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/28
-----------------------------------------------------------------------------

============================================================================*/
#include "DishForm.h"
#include "DishMaker.h"
#include "FoodFallback.h"       // HashString

#include <algorithm>

static const size_t kOffered = 4;

static const char* const kAll = "";
static const char* const kMeaty = "chicken beef pork seafood tofu meat";
static const char* const kFilling = "chicken beef pork seafood tofu meat egg potato tomato vegetable fruit";      // all but noodles and rice

static const DishForm kForms[] =
{
    //  name           nameJa            method   fits                          dessert  look
    { "Gyoza",         "ぎょうざ",       "fry",   kFilling,                     false, "five crescent dumplings in a row with crisp brown bottoms, on a long narrow plate" },
    { "Tempura",       "天ぷら",         "fry",   kFilling,                     false, "a tall airy pile in light crispy batter, on paper in a bamboo basket" },
    { "Croquettes",    "コロッケ",       "fry",   kAll,                         false, "round breaded croquettes, the front one cut open to show the filling, with shredded cabbage" },
    { "Spring Rolls",  "春巻き",         "fry",   kAll,                         false, "golden rolls stacked like a small tower, one cut open to show the filling" },
    { "Omelet",        "オムレツ",       "fry",   "egg",                        false, "one plump folded omelet with a filling that spills out at one end" },
    { "Fried Rice",    "チャーハン",     "fry",   "rice egg",                   false, "a round dome of fried rice with bits all over it, on a plate with a red zigzag rim" },
    { "Yakisoba",      "焼きそば",       "fry",   "noodles",                    false, "a wild heap of brown fried noodles, on a black iron plate" },
    { "Pancakes",      "パンケーキ",     "fry",   kAll,                         true,  "a high stack of fluffy pancakes with sauce running down the sides" },

    { "Ramen",         "ラーメン",       "boil",  "noodles",                    false, "a big noodle soup bowl, the toppings laid out in neat sections on top" },
    { "Pasta",         "パスタ",         "boil",  "noodles tomato seafood egg", false, "a twirled nest of pasta in the middle of a wide plate" },
    { "Cold Noodles",  "冷やしめん",     "boil",  "noodles",                    false, "cold noodles with thin colorful strips laid out like a fan, in a glass bowl" },
    { "Wontons",       "ワンタン",       "boil",  kFilling,                     false, "silky wontons floating in clear golden soup, in a small deep bowl" },
    { "Dango",         "だんご",         "boil",  "rice potato fruit tofu",     true,  "three sticks with round glossy dumplings, on a leaf" },

    { "Curry",         "カレー",         "stew",  kAll,                         false, "an oval plate, half white rice and half thick curry with big chunks" },
    { "Hot Pot",       "なべ",           "stew",  kAll,                         false, "a wide clay pot full of bubbling soup, everything sorted in groups" },
    { "Stew",          "シチュー",       "stew",  kFilling,                     false, "chunks in thick sauce in a small black iron pot" },
    { "Soup",          "スープ",         "stew",  kAll,                         false, "a creamy soup in a wide cup with two handles, a swirl on top" },
    { "Rice Bowl",     "どん",           "stew",  "rice egg chicken beef pork seafood meat tofu", false, "a deep bowl of rice completely covered with the topping" },

    { "Skewers",       "くし焼き",       "grill", kMeaty,                       false, "three grilled sticks side by side, shiny with sauce" },
    { "Steak",         "ステーキ",       "grill", kMeaty,                       false, "one thick slab with dark grill marks, on a hot iron plate" },
    { "Burger",        "バーガー",       "grill", kFilling,                     false, "a tall burger with many layers between two round buns" },
    { "Tacos",         "タコス",         "grill", kFilling,                     false, "three folded tacos standing in a row, full to the top" },
    { "Rice Balls",    "おにぎり",       "grill", "rice",                       false, "three grilled triangle rice balls with a crisp brown skin, one bitten open" },

    { "Pizza",         "ピザ",           "bake",  kFilling,                     false, "a whole round pizza, one slice pulled away with long melted cheese" },
    { "Pie",           "パイ",           "bake",  kFilling,                     false, "a round golden pie with a lattice crust, one piece cut out to show the filling" },
    { "Gratin",        "グラタン",       "bake",  kAll,                         false, "an oval dish with a bubbling brown cheese crust" },
    { "Stuffed Bun",   "パン",           "bake",  kFilling,                     false, "one big shiny bread bun torn in half, the filling coming out" },
    { "Cake",          "ケーキ",         "bake",  kAll,                         true,  "one tall slice of layer cake with cream" },

    { "Sushi",         "すし",           "raw",   "rice seafood egg beef tofu meat", false, "six pieces of sushi in two neat rows, on a wooden board" },
    { "Salad",         "サラダ",         "raw",   kAll,                         false, "a colorful mountain of salad in a clear glass bowl" },
    { "Carpaccio",     "カルパッチョ",   "raw",   "seafood beef meat tomato fruit vegetable", false, "very thin slices laid out in a flower circle, on a flat dark plate" },
    { "Sandwich",      "サンド",         "raw",   kFilling,                     false, "two thick triangle sandwiches, the cut side with all layers to the front" },
    { "Parfait",       "パフェ",         "raw",   kAll,                         true,  "a tall glass with many colored layers and a high top" },
};

int DishFormCount()
{
    return sizeof(kForms) / sizeof(kForms[0]);
}

const DishForm& GetDishForm(int index)
{
    return kForms[index];
}

const DishForm* FindDishForm(const string& name)
{
    for (const DishForm& form : kForms)
    {
        if (name == form.name)
        {
            return &form;
        }
    }
    return nullptr;
}

static bool Fits(const DishForm& form, const vector<Ingredient>& items)
{
    const string all = form.fits;
    if (all.empty())
    {
        return true;
    }
    for (const Ingredient& item : items)
    {
        if (item.role == kRole_Main)
        {
            // The first main decides. A typed one can have no tag: then everything is fine.
            return item.tag.empty() || all.find(item.tag) != string::npos;
        }
    }
    return true;
}

static bool IsSweet(const vector<Ingredient>& items)
{
    const Taste sum = SumTaste(items);
    return sum.value[TASTE_SWEET] >= 3 && sum.value[TASTE_SWEET] == *max_element(begin(sum.value), end(sum.value));
}

vector<const DishForm*> OfferDishForms(const vector<Ingredient>& items, const deque<string>& recent)
{
    const bool sweet = IsSweet(items);
    vector<const DishForm*> possible;
    for (const DishForm& form : kForms)
    {
        if (Fits(form, items) && (sweet || !form.dessert))
        {
            possible.push_back(&form);
        }
    }

    // Shuffled by the recipe
    const string key = RecipeKey(items);
    sort(possible.begin(), possible.end(), [&key](const DishForm* a, const DishForm* b)
    {
        return HashString(key + a->name) < HashString(key + b->name);
    });

    // 1st round: new forms, each with another method. 2nd: new forms. 3rd: whatever is left.
    vector<const DishForm*> offer;
    for (int round = 0; round < 3; round++)
    {
        for (const DishForm* form : possible)
        {
            const bool taken = find(offer.begin(), offer.end(), form) != offer.end();
            const bool old = find(recent.begin(), recent.end(), form->name) != recent.end();
            const bool sameMethod = any_of(offer.begin(), offer.end(), [form](const DishForm* o) { return string(o->method) == form->method; });
            if (offer.size() < kOffered && !taken && (!old || round == 2) && (!sameMethod || round >= 1))
            {
                offer.push_back(form);
            }
        }
    }
    return offer;
}
