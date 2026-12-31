// Tests for the AI pictures of the dishes.
// Part 1 needs no internet. Part 2 paints 6 dishes with the real AI (about 0.03 dollars each).
#ifdef _WIN32
#include <windows.h>
#endif
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <thread>
#include "AIService.h"
#include "ImageService.h"

static int g_Failures = 0;

static void Check(const string& what, bool ok)
{
    cout << (ok ? "PASS  " : "FAIL  ") << what << endl;
    g_Failures += ok ? 0 : 1;
}

static vector<Ingredient> Items(const vector<string>& names)
{
    vector<Ingredient> items;
    for (const string& n : names)
    {
        items.push_back(GetIngredient(FindIngredient(n)));
    }
    return items;
}

static void TestParts()
{
    string out, error;
    Check("base64: 'Man' and 'Ma'", DecodeBase64("TWFu", out) && out == "Man" && DecodeBase64("TWE=", out) && out == "Ma");
    Check("base64: a wrong letter is refused", !DecodeBase64("TW?u", out));
    Check("a PNG is read", ParseImageResponse(R"({"data":[{"b64_json":"iVBORw0KGgo="}]})", out, error) && out.size() == 8);
    Check("something else is not a PNG", !ParseImageResponse(R"({"data":[{"b64_json":"TWFu"}]})", out, error));
    Check("an API error is not a picture", !ParseImageResponse(R"({"error":{"message":"no credit"}})", out, error));
    Check("its message is kept: " + error, error == "no credit");
    Check("the file name is always the same", DishPictureFile("recipe:beef") == DishPictureFile("recipe:beef") && DishPictureFile("recipe:beef") != DishPictureFile("recipe:pork"));

    const vector<Ingredient> items = Items({ "Chili", "Dragon meat", "Potato" });
    FoodData dish = MakeOfflineDish(items);
    dish.cookMethod = "stew";
    const string prompt = DishPicturePrompt(dish, items);
    Check("the main is the star, not the first ingredient", prompt.find("The Dragon meat is the star") != string::npos);
    Check("a stew comes in a pot", prompt.find("small black pot") != string::npos);
    dish.form = "Pie";
    const string piePrompt = DishPicturePrompt(dish, items);
    Check("a pie looks like a pie, not like a stew", piePrompt.find("lattice crust") != string::npos && piePrompt.find("small black pot") == string::npos);
    Check("the body is JSON", json::parse(BuildImageRequestBody(prompt)).value("background", "") == "transparent");
}

static void TestLive()
{
    const string key = LoadApiKey("api_key.txt");
    if (key.empty())
    {
        cout << "-- no api_key.txt: the live test is skipped --" << endl;
        return;
    }
    cout << endl << "-- the real AI: look at the files in the cache folder --" << endl;

    ImageService service;
    service.Start(key);
    const vector<vector<string>> recipes =
    {
        { "Kraken leg", "Lemon" },
        { "Durian", "Egg", "Sugar" },
        { "Mandrake", "Chicken", "Salt" },
        { "Dragon meat", "Potato" },
        { "Beef", "Chili", "Chili", "Chili" },
        { "Pork", "Ghost pepper" },
    };
    const char* const forms[] = { "Hot Pot", "Cake", "Gratin", "Steak", "Burger", "Gyoza" };
    for (size_t i = 0; i < recipes.size(); i++)
    {
        const vector<Ingredient> items = Items(recipes[i]);
        FoodData dish = MakeOfflineDish(items);
        dish.form = forms[i];
        dish.cookMethod = FindDishForm(dish.form)->method;
        dish.name = RecipeNames({ items[0] }) + " " + dish.form;
        const auto start = chrono::steady_clock::now();
        service.Request(dish.recipe, DishPicturePrompt(dish, items));

        ImageResult r;
        while (!service.Poll(r))
        {
            this_thread::sleep_for(chrono::milliseconds(50));
        }
        const double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
        Check(RecipeNames(items) + "  (" + to_string((int)(seconds + 0.5)) + " s)  " + (r.file.empty() ? r.error : r.file), !r.file.empty());
    }
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    TestParts();
    TestLive();
    cout << endl << (g_Failures == 0 ? "All tests passed." : to_string(g_Failures) + " FAILED") << endl;
    return g_Failures == 0 ? 0 : 1;
}
