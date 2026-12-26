// Tests the ingredient redesign without the game: the table, what falls, recipes, dishes, damage.
// Part 1 needs no internet. Part 2 asks the real AI for 8 dishes (only if api_key.txt is there).
// Only one test program may be built at a time: Properties -> Excluded From Build.
#ifdef _WIN32
#include <windows.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include "DishMaker.h"
#include "FoodCache.h"
#include "OpenAiApi.h"
#include "HttpClient.h"

static int g_Failures = 0;

static void Check(const string& name, bool ok)
{
    cout << (ok ? "PASS  " : "FAIL  ") << name << endl;
    if (!ok)
    {
        g_Failures++;
    }
}

static vector<Ingredient> Items(const vector<string>& names)
{
    vector<Ingredient> items;
    for (const string& name : names)
    {
        const int i = FindIngredient(name);
        if (i < 0)
        {
            Check("\"" + name + "\" is in the table", false);
            continue;
        }
        items.push_back(GetIngredient(i));
    }
    return items;
}

static void TestTable()
{
    cout << "-- table --" << endl;
    bool budget = true, tags = true, icons = true;
    int mains = 0;
    for (int i = 0; i < IngredientCount(); i++)
    {
        const Ingredient& item = GetIngredient(i);
        budget = budget && TasteTotal(item.taste) <= TasteBudget(item.rarity) && TasteTotal(item.taste) > 0;
        icons = icons && item.icon == i;
        const vector<string>& all = IngredientTags();
        tags = tags && (item.tag.empty() || find(all.begin(), all.end(), item.tag) != all.end());
        mains += (item.role == kRole_Main) ? 1 : 0;
    }
    Check("every row is inside its taste budget", budget);
    Check("every tag is in IngredientTags()", tags);
    Check("icon number = row number", icons);
    Check("mains and seasonings: " + to_string(mains) + " + " + to_string(IngredientCount() - mains), mains >= 10 && mains < IngredientCount());
}

static void TestDrops()
{
    cout << "-- what falls --" << endl;
    mt19937 random(1);
    DropDirector director;
    Taste need;
    need.value[TASTE_SOUR] = 3;

    int gapMain = 0, worstMain = 0, gapHelp = 0, worstHelp = 0;
    int rarity[kRarity_Max] = {};
    const int N = 20000;
    for (int i = 0; i < N; i++)
    {
        const Ingredient& item = GetIngredient(PickDrop(director, need, random));
        rarity[item.rarity]++;
        gapMain = (item.role == kRole_Main) ? 0 : gapMain + 1;
        gapHelp = (item.taste.value[TASTE_SOUR] >= 2) ? 0 : gapHelp + 1;
        worstMain = max(worstMain, gapMain);
        worstHelp = max(worstHelp, gapHelp);
    }
    printf("      common %.0f %%, rare %.0f %%, legendary %.0f %%\n", 100.0 * rarity[0] / N, 100.0 * rarity[1] / N, 100.0 * rarity[2] / N);
    Check("never more than 2 drops in a row without a main", worstMain <= 2);
    Check("something sour at least every 4 drops", worstHelp <= 3);
    Check("rarity close to 70 / 25 / 5", abs(rarity[0] - 14000) < 700 && abs(rarity[1] - 5000) < 600 && abs(rarity[2] - 1000) < 300);
}

static void TestRecipes()
{
    cout << "-- recipes --" << endl;
    Check("the order of picking doesn't matter", RecipeKey(Items({ "Beef", "Chili", "Salt" })) == RecipeKey(Items({ "Salt", "Beef", "Chili" })));
    Check("a different amount is a different recipe", RecipeKey(Items({ "Beef", "Chili" })) != RecipeKey(Items({ "Beef", "Chili", "Chili" })));
    Check("salt + chili + lemon: no main", !HasMain(Items({ "Salt", "Chili", "Lemon" })));
    Check("with tofu: a main", HasMain(Items({ "Salt", "Tofu" })));

    const Taste t = SumTaste(Items({ "Dragon meat", "Chili", "Ghost pepper" }));
    Check("tastes are added: spicy 5 + 3 + 5, stops at 10", t.value[TASTE_SPICY] == 10 && t.value[TASTE_SALTY] == 2);
    Check("stricter for stronger dishes: 3, 5, 7, 8", HarmonyNeeded(6) == 3 && HarmonyNeeded(12) == 5 && HarmonyNeeded(18) == 7 && HarmonyNeeded(25) == 8);

    FoodData ai;
    ai.name = "Dragon Chili Steak";
    ai.harmony = 5;
    ai.reason = "Fire loves fire!";
    FoodData dish = ai;
    FinishDish(dish, Items({ "Dragon meat", "Chili" }));                       // total 10: needs 5
    Check("harmony 5, total 10: can be eaten", !dish.bad && dish.name == "Dragon Chili Steak" && dish.spicy == 8 && dish.isFood);
    dish = ai;
    FinishDish(dish, Items({ "Dragon meat", "Chili", "Chili", "Salt" }));      // total 15: needs 7
    Check("harmony 5, total 15: " + dish.name, dish.bad && dish.spicy == 0 && dish.name != "Dragon Chili Steak");
    dish = ai;
    dish.harmony = 0;
    FinishDish(dish, Items({ "Dragon meat" }));
    Check("one ingredient alone is never bad", !dish.bad);
}

static void TestTyped()
{
    cout << "-- typed ingredients --" << endl;
    FoodData f;
    f.kind = "ingredient";
    f.name = "Unicorn meat";
    f.canonical = "unicorn meat";
    f.sweet = 3; f.salty = 3; f.spicy = 2;
    f.ingredients = { "meat" };
    SanitizeFood(f);
    Ingredient item = IngredientFromFood(f);
    Check("unicorn meat: a main, 8 points cut down to 5", item.role == kRole_Main && TasteTotal(item.taste) == 5 && item.icon == kIconMystery);
    f.name = "\xE3\x83\xAC\xE3\x83\xA2\xE3\x83\xB3";      // lemon in Japanese
    f.canonical = "lemon";
    item = IngredientFromFood(f);
    Check("lemon in Japanese: our own Lemon row", item.name == "Lemon" && item.role == kRole_Seasoning && item.icon == 15);
}

static void TestCache()
{
    cout << "-- cache --" << endl;
    const char* path = "test_dishes.json";
    remove(path);
    const vector<Ingredient> items = Items({ "Kraken leg", "Phoenix egg", "Thunder ginger", "Mermaid salt", "Dragon meat" });
    FoodData ai;
    ai.kind = "dish";
    ai.name = "Kraken Thunder Bowl";
    ai.nameJa = "\xE9\xB3\xA5";
    ai.harmony = 9;
    {
        FoodCache cache;
        cache.Load(path);
        cache.AddRecipe(RecipeKey(items), ai);
    }
    FoodCache cache;
    cache.Load(path);
    FoodData back;
    const bool found = cache.Find(RecipeKey(items), back);
    Check("a long recipe comes back from the file", found && back.name == "Kraken Thunder Bowl" && back.harmony == 9 && !back.nameJa.empty());
    remove(path);
}

static void TestReply()
{
    cout << "-- the AI's reply --" << endl;
    const string good = R"({"choices":[{"message":{"content":"{\"name\":\"Fire Noodles\",\"name_ja\":\"x\",\"description\":\"Hot.\",\"cook_method\":\"boil\",\"harmony\":8,\"reason\":\"ok\"}"}}]})";
    FoodData f;
    string error;
    Check("a good reply is read", ParseDishResponse(good, f, error) && f.name == "Fire Noodles" && f.cookMethod == "boil" && f.harmony == 8 && f.isFood);
    Check("an API error is not a dish", !ParseDishResponse(R"({"error":{"message":"no money"}})", f, error));
    Check("a reply without a name is not a dish", !ParseDishResponse(R"({"choices":[{"message":{"content":"{}"}}]})", f, error));
    const json body = json::parse(BuildDishRequestBody(Items({ "Beef", "Chili" })));
    Check("the request names the ingredients", body["messages"][1]["content"] == "Ingredients: Beef, Chili");
}

static void TestDamage()
{
    cout << "-- damage --" << endl;
    Order o;
    o.need.value[TASTE_SPICY] = 5;
    o.damage = 10.0f;
    FoodData hot;
    hot.kind = "dish"; hot.name = "hot"; hot.spicy = 6;
    SanitizeFood(hot);
    auto damage = [&](CookQuality q, int opening) { return JudgeDish(o, hot, q, opening).damage; };
    Check("hit: 10 / 8 / 12 for Good / Bad / Perfect", fabs(damage(kCook_Good, 0) - 10) < 0.01 && fabs(damage(kCook_Bad, 0) - 8) < 0.01 && fabs(damage(kCook_Perfect, 0) - 12) < 0.01);
    Check("REST 15, CHANCE TIME 20", fabs(damage(kCook_Good, kOpening_Rest) - 15) < 0.01 && fabs(damage(kCook_Good, kOpening_Chance) - 20) < 0.01);
    hot.spicy = 4;
    Check("spicy 4 of 5: almost, 5 damage", JudgeDish(o, hot, kCook_Good).partial && fabs(damage(kCook_Good, 0) - 5) < 0.01);
    hot.spicy = 3;
    Check("spicy 3 of 5: miss", damage(kCook_Good, 0) == 0.0f);
    hot.spicy = 9; hot.bad = true; hot.reason = "Too much fire!";
    const ServeResult r = JudgeDish(o, hot, kCook_Good, kOpening_Chance);
    const bool known[TASTE_COUNT] = {};
    Check("a bad dish never hits: " + DishMessage(o, hot, r, known), !r.met && !r.partial && r.damage == 0.0f);
    hot.bad = false; hot.spicy = 1;
    Check("a hidden taste is not named", DishMessage(o, hot, JudgeDish(o, hot, kCook_Good), known).find("spicy") == string::npos);
}

// Can every order be met offline with at most 5 common ingredients?
static void TestOrders()
{
    cout << "-- orders, offline, common ingredients only --" << endl;
    vector<int> common;
    for (int i = 0; i < IngredientCount(); i++)
    {
        if (GetIngredient(i).rarity == kRarity_Common)
        {
            common.push_back(i);
        }
    }
    for (int o = 0; o < OrderCount(); o++)
    {
        const Order& order = GetOrder(o);
        string best;
        size_t bestSize = 99;
        vector<int> pick;
        // Every combination with repeats, smallest first
        for (size_t size = 1; size <= 5 && best.empty(); size++)
        {
            pick.assign(size, 0);
            while (best.empty())
            {
                vector<Ingredient> items;
                for (int p : pick)
                {
                    items.push_back(GetIngredient(common[p]));
                }
                if (HasMain(items) && JudgeDish(order, MakeOfflineDish(items), kCook_Good).met)
                {
                    best = RecipeNames(items);
                    bestSize = size;
                }
                size_t k = size;                                    // the next combination
                while (k > 0 && pick[k - 1] == (int)common.size() - 1) { k--; }
                if (k == 0) { break; }
                const int next = pick[k - 1] + 1;
                for (size_t j = k - 1; j < size; j++) { pick[j] = next; }
            }
        }
        Check("order " + to_string(o + 1) + ": " + (best.empty() ? "impossible" : best), bestSize <= 5);
    }
}

static void TestLive()
{
    ifstream file("api_key.txt");
    string key;
    getline(file, key);
    while (!key.empty() && (key.back() == '\r' || key.back() == ' '))
    {
        key.pop_back();
    }
    if (key.empty())
    {
        cout << "-- no api_key.txt: the live test is skipped --" << endl;
        return;
    }

    cout << "-- the real AI (read these yourself) --" << endl;
    const vector<vector<string>> recipes =
    {
        // cozy names
        { "Beef", "Potato", "Tomato" },
        { "Pork", "Umeboshi" },
        { "Kraken leg", "Lemon", "Garlic" },
        // plain names, with ingredients
        { "Fish", "Salt", "Lemon" },
        { "Shrimp", "Chili", "Garlic" },
        { "Chicken", "Honey", "Garlic" },
        // cool names: something legendary is in it
        { "Dragon meat", "Potato" },
        { "Phoenix egg", "Rice", "Soy sauce" },
    };
    for (const vector<string>& names : recipes)
    {
        const vector<Ingredient> items = Items(names);
        const HttpResult http = HttpPostJson(kOpenAiHost, kOpenAiPath, BuildOpenAiHeaders(key), BuildDishRequestBody(items), 15000);
        FoodData f;
        string error = http.ok ? "HTTP " + to_string(http.status) : http.error;
        if (!http.ok || http.status != 200 || !ParseDishResponse(http.body, f, error))
        {
            Check(RecipeNames(items) + ": " + error, false);
            continue;
        }
        cout << endl << RecipeNames(items) << endl;
        cout << "   " << f.name << " / " << f.nameJa << "  [" << f.cookMethod << "]" << endl;
        cout << "   " << f.description << endl;
        cout << "   harmony " << f.harmony << " of " << HarmonyNeeded(TasteTotal(SumTaste(items))) << " needed: " << f.reason;
        FinishDish(f, items);
        cout << (f.bad ? "  -> BAD: " + f.name : "  -> ok") << endl;
    }
    cout << endl;
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    TestTable();
    TestDrops();
    TestRecipes();
    TestTyped();
    TestCache();
    TestReply();
    TestDamage();
    TestOrders();
    TestLive();

    cout << endl << (g_Failures == 0 ? "All tests passed." : to_string(g_Failures) + " FAILED") << endl;
    return g_Failures == 0 ? 0 : 1;
}
