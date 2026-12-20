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
#include <cstdio>
#include <cmath>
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
    Check("cook: Bad x0.8", CookMultiplier(kCook_Bad) == 0.8f);
    Check("cook: Good x1.0", CookMultiplier(kCook_Good) == 1.0f);
    Check("cook: Perfect x1.2", CookMultiplier(kCook_Perfect) == 1.2f);
    Check("cook: names", string(CookQualityName(kCook_Perfect)) == "Perfect" && string(CookQualityName(kCook_Bad)) == "Bad");

    FoodData mapo = Dish("mapo tofu", 1, 6, 0, 7, "chinese", {});
    FoodData even = Dish("even", 0, 5, 5, 0, "other", {});
    FoodData none = Dish("plain", 0, 0, 0, 0, "other", {});
    Check("strongest taste of mapo tofu is spicy", StrongestTaste(mapo) == TASTE_SPICY);
    Check("a tie goes to the first taste (salty before sour)", StrongestTaste(even) == TASTE_SALTY);
    Check("no taste at all -> -1", StrongestTaste(none) == -1);
}

// One food in a serve: Good and served for the first time, unless told otherwise.
static ServeFood S(const FoodData& food, CookQuality quality = kCook_Good, int timesServed = 0)
{
    ServeFood f;
    f.food = &food;
    f.quality = quality;
    f.timesServed = timesServed;
    return f;
}

static bool Near(float a, float b)
{
    return fabsf(a - b) < 0.001f;
}

static void TestRules()
{
    FoodData hotpot = Dish("sichuan hot pot", 0, 7, 0, 10, "chinese", { "beef", "chili", "garlic" });
    FoodData mapo = Dish("mapo tofu", 1, 6, 0, 7, "chinese", { "tofu", "pork", "chili", "garlic" });
    FoodData curry = Dish("curry", 3, 5, 0, 4, "japanese", { "onion", "potato", "rice" });
    FoodData ramen = Dish("ramen", 1, 6, 0, 1, "japanese", { "noodles", "pork", "egg" });

    Order spicy10 = MakeOrder(0, 0, 0, 10, "", "");

    {
        const ServeFood foods[] = { S(mapo), S(curry) };
        ServeResult r = JudgeServe(spicy10, foods, 2);
        Check("mapo tofu + curry (spicy 11) meets spicy 10", r.met && !r.critical);
        Check("2 first-time dishes do 10 x 1.2 = 12", Near(r.damage, 12.0f));
        cout << "      " << ServeMessage(spicy10, r, foods, 2) << endl;
    }
    {
        const ServeFood foods[] = { S(hotpot) };
        ServeResult r = JudgeServe(spicy10, foods, 1);
        Check("1 hot pot alone meets spicy 10: critical, 10 x 1.2 x 2 = 24", r.met && r.critical && Near(r.damage, 24.0f));
    }
    {
        const ServeFood foods[] = { S(hotpot, kCook_Perfect) };
        ServeResult r = JudgeServe(spicy10, foods, 1);
        Check("Perfect cook: 10 x 1.2 x 1.2 x 2 = 28.8", Near(r.damage, 28.8f) && r.perfect);
    }
    {
        const ServeFood foods[] = { S(hotpot, kCook_Good, 1) };
        Check("2nd time served: 10 x 0.8 x 2 = 16", Near(JudgeServe(spicy10, foods, 1).damage, 16.0f));
        const ServeFood again[] = { S(hotpot, kCook_Good, 5) };
        Check("6th time served: 10 x 0.6 x 2 = 12", Near(JudgeServe(spicy10, again, 1).damage, 12.0f));
    }
    {
        const ServeFood foods[] = { S(hotpot), S(mapo), S(curry) };
        ServeResult r = JudgeServe(spicy10, foods, 3);
        Check("3 dishes: no critical, 10 x 1.2 = 12", r.met && !r.critical && Near(r.damage, 12.0f));
    }
    {
        const ServeFood foods[] = { S(hotpot, kCook_Perfect, 0), S(mapo, kCook_Bad, 2) };
        ServeResult r = JudgeServe(spicy10, foods, 2);
        Check("averaged per food: (1.2 x 1.2 + 0.6 x 0.8) / 2 x 10 = 9.6", Near(r.damage, 9.6f));
    }
    {
        const ServeFood foods[] = { S(mapo) };
        ServeResult r = JudgeServe(spicy10, foods, 1);
        Check("mapo tofu alone (spicy 7 = 70 %): partial, half of 12 = 6", !r.met && r.partial && Near(r.damage, 6.0f));
        Check("the partial marks spicy as too low", !r.tasteOK[TASTE_SPICY] && r.tasteOK[TASTE_SWEET]);
        cout << "      " << ServeMessage(spicy10, r, foods, 1) << endl;
    }
    {
        const ServeFood foods[] = { S(ramen) };
        ServeResult r = JudgeServe(spicy10, foods, 1);
        Check("ramen (spicy 1) is a miss: no damage", !r.met && !r.partial && r.damage == 0.0f);
        cout << "      " << ServeMessage(spicy10, r, foods, 1) << endl;
    }
    {
        Order japaneseSpicy = MakeOrder(0, 0, 0, 10, "", "japanese");
        const ServeFood foods[] = { S(hotpot) };
        ServeResult r = JudgeServe(japaneseSpicy, foods, 1);
        Check("wrong cuisine is still a hit, at half damage (12)", r.met && !r.cuisineOK && Near(r.damage, 12.0f));
        cout << "      " << ServeMessage(japaneseSpicy, r, foods, 1) << endl;
    }
    {
        Order japaneseSalty = MakeOrder(0, 10, 0, 0, "", "japanese");
        const ServeFood foods[] = { S(ramen), S(curry) };
        ServeResult r = JudgeServe(japaneseSalty, foods, 2);
        Check("every dish japanese = full damage (12)", r.met && r.cuisineOK && Near(r.damage, 12.0f));

        const ServeFood mixed[] = { S(ramen), S(mapo) };
        r = JudgeServe(japaneseSalty, mixed, 2);
        Check("one chinese dish among them = half damage (6)", r.met && !r.cuisineOK && Near(r.damage, 6.0f));
    }
    {
        Order garlicSalty = MakeOrder(0, 5, 0, 0, "garlic", "");
        const ServeFood foods[] = { S(ramen) };
        ServeResult r = JudgeServe(garlicSalty, foods, 1);
        Check("missing garlic is a miss, even with salty reached (no partial either)", !r.met && !r.partial && !r.ingredientOK && r.tasteOK[TASTE_SALTY]);
        cout << "      " << ServeMessage(garlicSalty, r, foods, 1) << endl;

        const ServeFood withGarlic[] = { S(ramen), S(mapo) };
        r = JudgeServe(garlicSalty, withGarlic, 2);
        Check("garlic in one of two dishes is enough", r.met && r.ingredientOK);
    }
    {
        FoodData sig = Dish("tonkotsu ramen with chili oil", 1, 6, 0, 10, "japanese", { "noodles", "chili" });
        sig.kind = "signature";
        const ServeFood foods[] = { S(sig, kCook_Perfect) };
        ServeResult r = JudgeServe(spicy10, foods, 1, kOpening_Rest);
        Check("the biggest serve is clamped to 4 x 10 = 40", Near(r.damage, 40.0f) && r.signature && r.firstTime);
        r = JudgeServe(spicy10, foods, 1, kOpening_Chance);
        Check("CHANCE TIME lifts the cap: 10 x 1.5 x 1.2 x 1.2 x 2 x 2 = 86.4 -> 60", Near(r.damage, 60.0f) && r.opening == kOpening_Chance);

        FoodData chili = Dish("chili", 0, 0, 0, 3, "other", { "chili" });
        chili.kind = "ingredient";
        Order japaneseSpicy4 = MakeOrder(0, 0, 0, 4, "", "japanese");
        const ServeFood tiny[] = { S(chili, kCook_Bad, 9) };
        ServeResult r2 = JudgeServe(japaneseSpicy4, tiny, 1);		// 10 x 0.24 x 0.5 (partial) x 0.5 (cuisine) = 0.6
        Check("the smallest hit still does at least 1", r2.partial && Near(r2.damage, 1.0f));
    }
    {
        const ServeFood foods[] = { S(hotpot) };
        const ServeResult rest = JudgeServe(spicy10, foods, 1, kOpening_Rest);
        Check("REST: x1.5 (24 -> 36), flagged for the popup", Near(rest.damage, 36.0f) && rest.opening == kOpening_Rest);
        const ServeResult chance = JudgeServe(spicy10, foods, 1, kOpening_Chance);
        Check("CHANCE TIME: x2 (24 -> 48)", Near(chance.damage, 48.0f) && chance.opening == kOpening_Chance);
        Check("no opening: not flagged", JudgeServe(spicy10, foods, 1).opening == kOpening_None);
        const ServeFood nothing[] = { S(Dish("plain rice", 0, 0, 0, 0, "japanese",{})) };
        Check("a miss during CHANCE TIME stays a miss (0 damage, not flagged)", JudgeServe(spicy10, nothing, 1, kOpening_Chance).damage == 0.0f && JudgeServe(spicy10, nothing, 1, kOpening_Chance).opening == kOpening_None);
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
                    ServeFood foods[MAX_SERVE];
                    int count = 0;
                    foods[count++] = S(dishes[a]);
                    if (b >= 0) { foods[count++] = S(dishes[b]); }
                    if (c >= 0) { foods[count++] = S(dishes[c]); }

                    ServeResult r = JudgeServe(order, foods, count);
                    if (r.damage > best)
                    {
                        best = r.damage;
                        bestNames.clear();
                        for (int i = 0; i < count; i++)
                        {
                            bestNames += (i > 0 ? " + " : "") + foods[i].food->name;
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

    TestRules();
    TestTiers();
    TestCacheAliases();
    TestOrdersOffline("../food/foods_fallback.json");
    TestCooking();

    cout << endl << (g_Failures == 0 ? "All tests passed." : to_string(g_Failures) + " FAILED") << endl;
    return g_Failures == 0 ? 0 : 1;
}