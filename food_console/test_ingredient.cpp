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

    // Risk: safe, risky, too much
    auto risk = [](const vector<string>& names) { return CheckRisk(Items(names)).risk; };
    Check("2 x Chili is safe", risk({ "Beef", "Chili", "Chili" }) == kRisk_Safe);
    Check("3 x Chili is risky", risk({ "Beef", "Chili", "Chili", "Chili" }) == kRisk_Risky && CheckRisk(Items({ "Beef", "Chili", "Chili", "Chili" })).reason == "3 x Chili");
    Check("4 x Chili is too much", risk({ "Beef", "Chili", "Chili", "Chili", "Chili" }) == kRisk_TooMuch);
    Check("2 x Chili + Wasabi is risky too (very spicy)", risk({ "Beef", "Chili", "Chili", "Wasabi" }) == kRisk_Risky);
    Check("4 x Beef is only a big portion", risk({ "Beef", "Beef", "Beef", "Beef", "Salt" }) == kRisk_Safe);
    Check("all four tastes at once is too much", risk({ "Beef", "Salt", "Sugar", "Lemon", "Chili" }) == kRisk_TooMuch);
    Check("something special makes it one step safer", risk({ "Durian", "Chili", "Chili", "Chili" }) == kRisk_Safe && risk({ "Beef", "Salt", "Moon honey", "Lemon", "Chili" }) == kRisk_Risky);
    Check("but 4 x Salt fails even with a dragon", risk({ "Dragon meat", "Salt", "Salt", "Salt", "Salt" }) == kRisk_TooMuch);

    // Every special main with every 1 or 2 normal ingredients
    int specials = 0, safe = 0;
    for (int s = 0; s < IngredientCount(); s++)
    {
        for (int a = 0; a < IngredientCount(); a++)
        {
            for (int b = a; b < IngredientCount(); b++)
            {
                const vector<Ingredient> items = { GetIngredient(s), GetIngredient(a), GetIngredient(b) };
                if (items[0].rarity != kRarity_Common && items[0].role == kRole_Main && items[1].rarity == kRarity_Common && items[2].rarity == kRarity_Common)
                {
                    specials++;
                    safe += CheckRisk(items).risk == kRisk_Safe;
                }
            }
        }
    }
    Check("durian, mandrake, ... + any 2 normal ones: " + to_string(safe) + " of " + to_string(specials) + " are safe, the others only risky", safe * 100 >= specials * 95);

    FoodData ai;
    ai.name = "Chili Volcano Steak";
    ai.harmony = 0;
    FoodData dish = ai;
    FinishDish(dish, Items({ "Beef", "Chili", "Chili", "Chili" }));
    Check("harmony 0 is no reason to fail", !dish.bad && dish.risky && dish.spicy == 9);
    BurnDish(dish);
    Check("a risky dish can burn: " + dish.name, dish.bad && dish.spicy == 0);
    dish = ai;
    FinishDish(dish, Items({ "Beef", "Salt", "Salt", "Salt", "Salt" }));
    Check("4 x Salt: " + dish.name + ". " + dish.reason, dish.bad && dish.name == "Salt Mountain");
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
    const vector<Ingredient> items = Items({ "Beef", "Chili" });
    const vector<const DishForm*> forms = OfferDishForms(items, {});
    const json body = json::parse(BuildDishRequestBody(items, forms));
    const json& choices = body["response_format"]["json_schema"]["schema"]["properties"]["form"]["enum"];
    Check("the AI can only choose an offered form", choices.size() == forms.size() && choices[0] == forms[0]->name);
    const string pie = R"({"choices":[{"message":{"content":"{\"form\":\"Pie\",\"name\":\"Rainy Beef Pie\",\"name_ja\":\"x\",\"description\":\"Hot.\",\"harmony\":8,\"reason\":\"ok\"}"}}]})";
    Check("a pie is baked", ParseDishResponse(pie, f, error) && f.form == "Pie" && f.cookMethod == "bake");
    Check("the request names the ingredients", body["messages"][1]["content"] == "Ingredients: Beef, Chili");
}

static void TestForms()
{
    cout << "-- dish forms --" << endl;
    bool methods = true;
    for (int i = 0; i < DishFormCount(); i++)
    {
        const vector<string>& all = CookMethods();
        methods = methods && find(all.begin(), all.end(), GetDishForm(i).method) != all.end();
    }
    Check(to_string(DishFormCount()) + " forms, every method is a real one", methods);

    bool four = true;
    for (int i = 0; i < IngredientCount(); i++)
    {
        if (GetIngredient(i).role == kRole_Main)
        {
            four = four && OfferDishForms({ GetIngredient(i) }, {}).size() == 4;
        }
    }
    Check("every main gets 4 forms to choose from", four);

    auto offers = [](const vector<Ingredient>& items, const string& name)
    {
        for (const DishForm* form : OfferDishForms(items, {}))
        {
            if (form->name == name || (name == "dessert" && form->dessert)) { return true; }
        }
        return false;
    };
    bool noDessert = true, onlyNoodles = true;
    for (int i = 0; i < IngredientCount(); i++)
    {
        const Ingredient& other = GetIngredient(i);
        noDessert = noDessert && (other.taste.value[TASTE_SWEET] >= 3 || !offers({ Items({ "Beef" })[0], other }, "dessert"));
        onlyNoodles = onlyNoodles && !offers({ Items({ "Beef" })[0], other }, "Ramen");
    }
    Check("a dessert only if it's sweet, ramen only with noodles", noDessert && onlyNoodles);

    // 200 random dishes. Someone who always takes the first form they are offered.
    mt19937 random(3);
    deque<string> recent;
    vector<int> used(DishFormCount(), 0);
    int repeats = 0;
    for (int n = 0; n < 200; n++)
    {
        vector<Ingredient> items;
        const int count = 2 + random() % 3;
        while ((int)items.size() < count || !HasMain(items))
        {
            if ((int)items.size() >= count) { items.clear(); }
            items.push_back(GetIngredient(random() % IngredientCount()));
        }
        const DishForm* form = OfferDishForms(items, recent)[0];
        repeats += find(recent.begin(), recent.end(), form->name) != recent.end();
        for (int i = 0; i < DishFormCount(); i++) { used[i] += (&GetDishForm(i) == form); }
        recent.push_back(form->name);
        if (recent.size() > 8) { recent.pop_front(); }
    }
    Check("200 dishes: no form comes back within 8 dishes", repeats == 0);
    Check("the most common form is at most 15 of 200 (" + to_string(*max_element(used.begin(), used.end())) + ")", *max_element(used.begin(), used.end()) <= 15);
}

static void TestDamage()
{
    cout << "-- damage --" << endl;
    Order o;
    o.need.value[TASTE_SPICY] = 5;
    o.damage = 10.0f;
    FoodData hot;
    hot.kind = "dish"; hot.name = "hot"; hot.spicy = 6;
    hot.harmony = 5;
    SanitizeFood(hot);
    auto damage = [&](CookQuality q, int opening) { return JudgeDish(o, hot, q, opening).damage; };
    Check("hit: 10 / 8 / 12 for Good / Bad / Perfect", fabs(damage(kCook_Good, 0) - 10) < 0.01 && fabs(damage(kCook_Bad, 0) - 8) < 0.01 && fabs(damage(kCook_Perfect, 0) - 12) < 0.01);
    Check("REST 15, CHANCE TIME 20", fabs(damage(kCook_Good, kOpening_Rest) - 15) < 0.01 && fabs(damage(kCook_Good, kOpening_Chance) - 20) < 0.01);
    hot.harmony = 9;
    Check("harmony 9, Delicious: 13", fabs(damage(kCook_Good, 0) - 13) < 0.01);
    hot.harmony = 2;
    Check("harmony 2, strange: 8", fabs(damage(kCook_Good, 0) - 8) < 0.01);
    hot.harmony = 5;
    hot.ingredients = { "seafood" };
    o.wish = "seafood";
    Check("the bonus wish: 15", fabs(damage(kCook_Good, 0) - 15) < 0.01 && JudgeDish(o, hot, kCook_Good).wishOK);
    o.wish = "egg";
    Check("a wish that isn't there costs nothing: 10", fabs(damage(kCook_Good, 0) - 10) < 0.01);
    o.wish = "";
    o.avoid = TASTE_SWEET;
    hot.sweet = 1;
    Check("NO sweet: 1 is still fine", JudgeDish(o, hot, kCook_Good).met);
    hot.sweet = 2;
    Check("NO sweet: 2 is only half", JudgeDish(o, hot, kCook_Good).partial && fabs(damage(kCook_Good, 0) - 5) < 0.01);
    o.avoid = -1;
    hot.sweet = 0;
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

static void TestOrderPicker()
{
    cout << "-- which order comes next --" << endl;
    mt19937 random(5);
    bool levels = true, twice = false, firstOK = true;
    vector<int> seen(OrderCount(), 0);
    for (int run = 0; run < 300; run++)
    {
        OrderPicker picker;
        int before = -1;
        for (int n = 1; n <= 12; n++)
        {
            const int i = PickOrder(picker, n, random);
            firstOK = firstOK && (n > 1 || i == 0);
            levels = levels && (n == 1 || GetOrder(i).level == GetPace(n).level);
            twice = twice || i == before;
            before = i;
            seen[i]++;
        }
    }
    Check("the first order is always the easy one", firstOK);
    Check("the level fits the order number", levels);
    Check("never the same order twice in a row", !twice);
    Check("every order comes up", *min_element(seen.begin(), seen.end()) > 0);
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
        int bestRisk = 0;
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
                    bestRisk = CheckRisk(items).risk;
                    bestSize = size;
                }
                size_t k = size;                                    // the next combination
                while (k > 0 && pick[k - 1] == (int)common.size() - 1) { k--; }
                if (k == 0) { break; }
                const int next = pick[k - 1] + 1;
                for (size_t j = k - 1; j < size; j++) { pick[j] = next; }
            }
        }
        static const char* const kRiskText[kRisk_Max] = { "safe", "RISKY", "too much" };
        Check(string("order: ") + order.say + "  -> " + (best.empty() ? "impossible" : best + "  (" + kRiskText[bestRisk] + ")"), bestSize <= 5);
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
        { "Beef", "Potato", "Tomato" },
        { "Fish", "Salt", "Lemon" },
        // the ones that were almost impossible
        { "Durian", "Sugar", "Egg" },
        { "Mandrake", "Salt", "Chicken" },
        { "Chicken", "Sage herb", "Lemon" },
        // too much of one thing
        { "Beef", "Chili", "Chili", "Chili" },
        { "Rice", "Rice", "Rice", "Honey" },
        // legendary
        { "Dragon meat", "Potato" },
    };
    deque<string> recent;
    for (const vector<string>& names : recipes)
    {
        const vector<Ingredient> items = Items(names);
        const vector<const DishForm*> forms = OfferDishForms(items, recent);
        const HttpResult http = HttpPostJson(kOpenAiHost, kOpenAiPath, BuildOpenAiHeaders(key), BuildDishRequestBody(items, forms), 15000);
        FoodData f;
        string error = http.ok ? "HTTP " + to_string(http.status) : http.error;
        if (!http.ok || http.status != 200 || !ParseDishResponse(http.body, f, error))
        {
            Check(RecipeNames(items) + ": " + error, false);
            continue;
        }
        recent.push_back(f.form);
        cout << endl << RecipeNames(items) << "   offered:";
        for (const DishForm* form : forms) { cout << " " << form->name << ","; }
        cout << endl;
        cout << "   " << f.name << " / " << f.nameJa << "  [" << f.cookMethod << "]" << endl;
        cout << "   " << f.description << endl;
        cout << "   harmony " << f.harmony << " (x" << HarmonyMultiplier(f.harmony) << "): " << f.reason;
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
    TestForms();
    TestDamage();
    TestOrderPicker();
    TestOrders();
    TestLive();

    cout << endl << (g_Failures == 0 ? "All tests passed." : to_string(g_Failures) + " FAILED") << endl;
    return g_Failures == 0 ? 0 : 1;
}
