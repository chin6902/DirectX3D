// Tests the battle rules (BattleRules.h) without the AI and without the game.
// Part 1: hand-made dishes, one line per rule, PASS or FAIL.
// Part 2: can every order be met with the offline table (foods_fallback.json)?
// Switch between main.cpp, test_openai.cpp and this file with
// Properties -> Excluded From Build (only one may be built at a time).
#ifdef _WIN32
#include <windows.h>
#endif
#include <iostream>
#include <fstream>
#include <vector>
#include<cstdio>
#include "BattleRules.h"
#include "FoodCache.h"

static int g_Failures = 0;

// A dish made by hand. The stats do not have to be what the AI would say;
// they only have to make each test easy to follow.
static FoodData Dish(const string& name, int sweet, int salty, int sour, int spicy,
    const string& cuisine, const vector<string>& ingredients)
{
    FoodData f;
    f.name = name;
    f.kind = "dish";
    f.sweet = sweet;
    f.salty = salty;
    f.sour = sour;
    f.spicy = spicy;
    f.cuisine = cuisine;
    f.ingredients = ingredients;
    SanitizeFood(f);    // same clamps and isFood rule as real dishes
    return f;
}

// A food as the AI might send it, before SanitizeFood.
static FoodData Raw(const string& kind, const string& canonical,
    int sweet, int salty, int sour, int spicy,
    int baseSweet, int baseSalty, int baseSour, int baseSpicy)
{
    FoodData f;
    f.name = canonical;
    f.kind = kind;
    f.canonical = canonical;
    f.sweet = sweet;
    f.salty = salty;
    f.sour = sour;
    f.spicy = spicy;
    f.baseSweet = baseSweet;
    f.baseSalty = baseSalty;
    f.baseSour = baseSour;
    f.baseSpicy = baseSpicy;
    SanitizeFood(f);
    return f;
}

static void Check(const string& name, bool ok)
{
    cout << (ok ? "PASS  " : "FAIL  ") << name << endl;
    if (!ok)
    {
        g_Failures++;
    }
}

static Order MakeOrder(int sweet, int salty, int sour, int spicy, const char* ingredient, const char* cuisine)
{
    Order o;
    o.need.value[TASTE_SWEET] = sweet;
    o.need.value[TASTE_SALTY] = salty;
    o.need.value[TASTE_SOUR] = sour;
    o.need.value[TASTE_SPICY] = spicy;
    o.ingredient = ingredient;
    o.cuisine = cuisine;
    o.damage = 10.0f;
    return o;
}

// Phase A: three languages, one cache entry.
static void TestCacheAliases()
{
    cout << endl;
    const string path = "test_cache.json";
    remove(path.c_str());

    FoodData ramen = Raw("dish", "ramen", 1, 6, 0, 1, 0, 0, 0, 0);
    ramen.name = "Ramen";
    FoodData ramenJa = Raw("dish", "ramen", 1, 8, 0, 3, 0, 0, 0, 0);   // the AI said other numbers this time
    ramenJa.name = "ラーメン";
    FoodData chair = Raw("not_food", "", 0, 0, 0, 0, 0, 0, 0, 0);
    chair.name = "chair";
    FoodData sig = Raw("signature", "tonkotsu ramen with chili oil", 1, 6, 0, 3, 1, 6, 0, 1);
    sig.name = "辣油とんこつラーメン";
    sig.cookMethod = "boil";

    {
        FoodCache cache;
        cache.Load(path);
        cache.Add("ramen", ramen);
        cache.Add("ラーメン", ramenJa);
        cache.Add("chair", chair);
        cache.Add("辣油とんこつラーメン", sig);
        Check("3 foods (ramen, chair, signature) for 4 typed words", cache.Count() == 3 && cache.AliasCount() == 4);
    }

    FoodCache cache;
    cache.Load(path);      // read back from the file
    FoodData f;
    Check("ラーメン is found after reloading", cache.Find("ラーメン", f));
    Check("ラーメン has ramen's stats (first answer wins)", f.salty == 6 && f.spicy == 1);
    Check("ラーメン keeps its Japanese name", f.name == "ラーメン");
    Check("ラーメン's canonical is ramen", f.canonical == "ramen");
    Check("chair is found and still refused", cache.Find("chair", f) && !f.isFood);
    Check("an unknown word is not found", !cache.Find("拉面", f));
    Check("the signature is found after reloading", cache.Find("辣油とんこつラーメン", f));
    Check("its canonical is read back, not made from the name", f.canonical == "tonkotsu ramen with chili oil");
    Check("its base is read back (plain spicy 1, with details 3)", f.baseSpicy == 1 && f.spicy == 3);
    Check("its cook method is read back", f.cookMethod == "boil");

    remove(path.c_str());
}

static void TestTiers()
{
    cout << endl;

    FoodData chili = Raw("ingredient", "chili", 0, 0, 0, 9, 0, 0, 0, 9);
    Check("an ingredient can be served", chili.isFood);
    Check("an ingredient's taste is capped at 3 (chili spicy 9 -> 3)", chili.spicy == 3);
    Check("an ingredient's base follows its taste", chili.baseSpicy == 3);

    // tonkotsu ramen 1/7/0/1 with chili oil; the AI says spicy 9 and salty 2
    FoodData sig = Raw("signature", "tonkotsu ramen with chili oil", 1, 2, 0, 9, 1, 7, 0, 1);
    Check("a signature can be served", sig.isFood);
    Check("a signature stays within base +2 (spicy 9 -> 3)", sig.spicy == 3);
    Check("a signature stays within base -2 (salty 2 -> 5)", sig.salty == 5);
    Check("a signature inside the range is kept (sweet 1)", sig.sweet == 1);
    Check("a signature keeps its base", sig.baseSpicy == 1 && sig.baseSalty == 7);

    FoodData edge = Raw("signature", "x", 0, 0, 0, 0, 0, 0, 0, 10);
    Check("base +-2 never leaves 0-10 (base 10, taste 0 -> 8)", edge.spicy == 8);

    FoodData dish = Raw("dish", " Mapo Tofu ", 1, 6, 0, 7, 0, 0, 0, 0);
    Check("a dish's base is set to its tastes", dish.baseSpicy == 7 && dish.baseSalty == 6);
    Check("canonical is lower case and trimmed", dish.canonical == "mapo tofu");

    FoodData hype = Raw("extra_words", "ramen", 0, 9, 0, 9, 0, 9, 0, 9);
    Check("hype words are refused", !hype.isFood);
    Check("a refused word has no stats", hype.spicy == 0 && hype.baseSpicy == 0);
    Check("a refused word has no canonical", hype.canonical.empty());
    Check("hype words have their own message", string(RefusalReason(hype)) == "No hype words. Describe the recipe instead!");

    FoodData noName = Raw("dish", "", 0, 6, 0, 0, 0, 6, 0, 0);
    noName.name = "Miso Soup";
    noName.canonical = "";
    SanitizeFood(noName);
    Check("empty canonical -> made from the name", noName.canonical == "miso soup");

    FoodData oddMethod = Raw("dish", "steak", 0, 5, 0, 0, 0, 5, 0, 0);
    oddMethod.cookMethod = "microwave";
    SanitizeFood(oddMethod);
    Check("an unknown cook method becomes fry", oddMethod.cookMethod == "fry");

    Check("tier: ingredient x0.5", TierMultiplier("ingredient") == 0.5f);
    Check("tier: dish x1.0", TierMultiplier("dish") == 1.0f);
    Check("tier: signature x1.5", TierMultiplier("signature") == 1.5f);
    Check("tier: refused x0", TierMultiplier("drink") == 0.0f);
}

static void TestCooking()
{
    cout << endl;
    Check("cook: Burnt x0.8", CookMultiplier(kCook_Burnt) == 0.8f);
    Check("cook: Good x1.0", CookMultiplier(kCook_Good) == 1.0f);
    Check("cook: Perfect x1.2", CookMultiplier(kCook_Perfect) == 1.2f);
    Check("cook: names", string(CookQualityName(kCook_Perfect)) == "Perfect" && string(CookQualityName(kCook_Burnt)) == "Burnt");

    FoodData mapo = Dish("mapo tofu", 1, 6, 0, 7, "chinese", {});
    FoodData even = Dish("even", 0, 5, 5, 0, "other", {});
    FoodData none = Dish("plain", 0, 0, 0, 0, "other", {});
    Check("strongest taste of mapo tofu is spicy", StrongestTaste(mapo) == TASTE_SPICY);
    Check("a tie goes to the first taste (salty before sour)", StrongestTaste(even) == TASTE_SALTY);
    Check("no taste at all -> -1", StrongestTaste(none) == -1);
}

static void TestRules()
{
    FoodData hotpot = Dish("sichuan hot pot", 0, 7, 0, 10, "chinese", { "beef", "chili", "garlic" });
    FoodData mapo = Dish("mapo tofu", 1, 6, 0, 7, "chinese", { "tofu", "pork", "chili", "garlic" });
    FoodData curry = Dish("curry", 3, 5, 0, 4, "japanese", { "onion", "potato", "rice" });
    FoodData ramen = Dish("ramen", 1, 6, 0, 1, "japanese", { "noodles", "pork", "egg" });

    Order spicy10 = MakeOrder(0, 0, 0, 10, "", "");

    {
        const FoodData* foods[] = { &mapo, &curry };
        ServeResult r = JudgeServe(spicy10, foods, 2);
        Check("mapo tofu + curry (spicy 11) meets spicy 10", r.met);
        Check("2 dishes do 10 x 1.5 = 15", r.damage == 15.0f);
        cout << "      " << ServeMessage(spicy10, r, foods, 2) << endl;
    }
    {
        const FoodData* foods[] = { &hotpot };
        ServeResult r = JudgeServe(spicy10, foods, 1);
        Check("1 hot pot meets spicy 10 and does 10 x 3 = 30", r.met && r.damage == 30.0f);
    }
    {
        const FoodData* foods[] = { &hotpot, &mapo, &curry };
        ServeResult r = JudgeServe(spicy10, foods, 3);
        Check("3 dishes do 10 x 1 = 10", r.met && r.damage == 10.0f);
    }
    {
        const FoodData* foods[] = { &mapo };
        ServeResult r = JudgeServe(spicy10, foods, 1);
        Check("mapo tofu alone (spicy 7) misses spicy 10", !r.met && r.damage == 0.0f);
        Check("the miss marks spicy as too low", !r.tasteOK[TASTE_SPICY] && r.tasteOK[TASTE_SWEET]);
        cout << "      " << ServeMessage(spicy10, r, foods, 1) << endl;
    }
    {
        Order japaneseSpicy = MakeOrder(0, 0, 0, 10, "", "japanese");
        const FoodData* foods[] = { &hotpot };
        ServeResult r = JudgeServe(japaneseSpicy, foods, 1);
        Check("wrong cuisine is still a hit, at half damage (15)", r.met && !r.cuisineOK && r.damage == 15.0f);
        cout << "      " << ServeMessage(japaneseSpicy, r, foods, 1) << endl;
    }
    {
        Order japaneseSalty = MakeOrder(0, 10, 0, 0, "", "japanese");
        const FoodData* foods[] = { &ramen, &curry };
        ServeResult r = JudgeServe(japaneseSalty, foods, 2);
        Check("every dish japanese = full damage", r.met && r.cuisineOK && r.damage == 15.0f);

        const FoodData* mixed[] = { &ramen, &mapo };
        r = JudgeServe(japaneseSalty, mixed, 2);
        Check("one chinese dish among them = half damage", r.met && !r.cuisineOK && r.damage == 7.5f);
    }
    {
        Order garlicSalty = MakeOrder(0, 5, 0, 0, "garlic", "");
        const FoodData* foods[] = { &ramen };
        ServeResult r = JudgeServe(garlicSalty, foods, 1);
        Check("missing garlic is a miss, even with salty reached", !r.met && !r.ingredientOK && r.tasteOK[TASTE_SALTY]);
        cout << "      " << ServeMessage(garlicSalty, r, foods, 1) << endl;

        const FoodData* withGarlic[] = { &ramen, &mapo };
        r = JudgeServe(garlicSalty, withGarlic, 2);
        Check("garlic in one of two dishes is enough", r.met && r.ingredientOK);
    }
    {
        const FoodData* foods[] = { &hotpot };
        Check("0 dishes is never a hit", !JudgeServe(spicy10, foods, 0).met);
        Check("4 dishes is never a hit", !JudgeServe(spicy10, foods, 4).met);
    }
}

// Tries every way to pick 1 to 3 dishes from the table (the same dish may be
// picked twice, the player can type it twice) and keeps the best damage.
static void TestOrdersOffline(const string& path)
{
    ifstream file(path);
    if (!file)
    {
        cout << "FAIL  could not open " << path << endl;
        g_Failures++;
        return;
    }

    vector<FoodData> dishes;
    json root = json::parse(file);
    for (auto& [key, value] : root["foods"].items())
    {
        FoodData f;
        if (FoodFromJson(value, f))
        {
            SanitizeFood(f);
            if (f.isFood)
            {
                dishes.push_back(f);
            }
        }
    }
    cout << endl << dishes.size() << " dishes in the offline table" << endl;

    const int n = (int)dishes.size();
    for (int o = 0; o < OrderCount(); o++)
    {
        const Order& order = GetOrder(o);
        float best = 0.0f;
        string bestNames;

        for (int a = 0; a < n; a++)
        {
            for (int b = -1; b < n; b++)            // -1 = no second dish
            {
                for (int c = -1; c < n; c++)        // -1 = no third dish
                {
                    if (b < 0 && c >= 0)
                    {
                        continue;                   // same as a pick with b, skip it
                    }
                    const FoodData* foods[MAX_SERVE];
                    int count = 0;
                    foods[count++] = &dishes[a];
                    if (b >= 0) { foods[count++] = &dishes[b]; }
                    if (c >= 0) { foods[count++] = &dishes[c]; }

                    ServeResult r = JudgeServe(order, foods, count);
                    if (r.damage > best)
                    {
                        best = r.damage;
                        bestNames.clear();
                        for (int i = 0; i < count; i++)
                        {
                            bestNames += (i > 0 ? " + " : "") + foods[i]->name;
                        }
                    }
                }
            }
        }

        bool ok = (best > 0.0f);
        Check("order " + to_string(o + 1) + " can be met offline"
            + (ok ? " (best " + to_string((int)best) + ": " + bestNames + ")" : ""), ok);
    }
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    //TestRules();
	//TestTiers();
	//TestCacheAliases(); 
    //TestOrdersOffline("../food/foods_fallback.json");
	TestCooking();

    cout << endl << (g_Failures == 0 ? "All tests passed." : to_string(g_Failures) + " FAILED") << endl;
    return g_Failures == 0 ? 0 : 1;
}