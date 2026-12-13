#include <windows.h>
#include <iostream>
#include <fstream>
#include <vector>
#include "HttpClient.h"
#include "OpenAiApi.h"

string LoadApiKey(const string& path)
{
    ifstream file(path);
    string key;
    getline(file, key);
    while (!key.empty() && (key.back() == '\r' || key.back() == ' '))
    {
        key.pop_back();
    }
    return key;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    string apiKey = LoadApiKey("api_key.txt");
    if (apiKey.empty())
    {
        cout << "api_key.txt missing or empty (looked in the working directory)" << endl;
        return 1;
    }
    cout << "key loaded: " << apiKey.size() << " characters" << endl << endl;   // never print the key itself

    // expectCuisine, expectCanonical and expectMethod: "" = not checked.
    // (A row with only 4 values leaves expectMethod empty: not checked.)
    struct Test { string word; string expect; string expectCuisine; string expectCanonical; string expectMethod = ""; };
    vector<Test> tests =
    {
        // one or two dishes from each cuisine
        { "ラーメン",                                    "dish", "japanese", "ramen", "boil" },
        { "カレーライス",                                "dish", "japanese", "" },   // from India, but the Japanese form
        { "麻婆豆腐",                                    "dish", "chinese", "mapo tofu", "" },   // fry or stew: both fair
        { "四川火鍋",                                    "dish", "chinese", "" },
        { "kimchi",                                     "dish", "korean", "kimchi", "raw" },
        { "bibimbap",                                   "dish", "korean", "" },
        { "tom yum",                                    "dish", "southeast_asian", "", "stew" },
        { "nasi lemak",                                 "dish", "southeast_asian", "nasi lemak" },
        { "pho",                                        "dish", "southeast_asian", "" },
        { "vindaloo",                                   "dish", "indian", "" },
        { "gulab jamun",                                "dish", "indian", "" },
        { "pizza",                                      "dish", "italian", "pizza", "bake" },
        { "carbonara",                                  "dish", "italian", "", "boil" },
        { "ratatouille",                                "dish", "french", "" },
        { "hamburger",                                  "dish", "american", "", "grill" },
        // no listed cuisine -> other
        { "tacos",                                      "dish", "other", "" },
        { "hummus",                                     "dish", "other", "" },
        // still a dish, cuisine not checked (could fairly be japanese or other)
        { "shortcake",                                  "dish", "", "", "bake" },
        // a taste word or another food inside an established name: still dish
        { "hot and sour soup",                          "dish", "chinese", "", "stew" },
        { "garlic bread",                               "dish", "", "" },
        { "spicy tuna roll",                            "dish", "", "", "raw" },
        // one dish, three languages, one canonical
        { "ramen",                                      "dish", "japanese", "ramen" },
        { "拉面",                                        "dish", "", "ramen" },
        // ingredients: accepted now (our code caps each taste at 4)
        { "chili",                                      "ingredient", "other", "chili", "raw" },
        { "lemon",                                      "ingredient", "other", "lemon" },
        { "醤油",                                        "ingredient", "other", "soy sauce" },
        // signature: a dish + real ingredients, toppings, sides or methods
        { "tonkotsu ramen with extra chili oil",        "signature", "japanese", "tonkotsu ramen with chili oil", "boil" },
        { "yuzu cheesecake with honey",                 "signature", "", "" },
        { "ramen with chili oil",                       "signature", "japanese", "" },   // a topping is not multiple
        { "curry with a fried egg",                     "signature", "", "" },
        { "チーズトッピングのカレー",                     "signature", "", "" },
        // hype words: refused
        { "the spiciest ramen in the universe",         "extra_words", "", "" },
        { "super spicy curry",                          "extra_words", "", "" },
        { "legendary curry",                            "extra_words", "", "" },
        { "100 ramen",                                  "extra_words", "", "" },
        { "extra spicy ramen with chili oil",           "extra_words", "", "" },   // one hype word is enough
        // the other refusals
        { "ramen and sushi",                            "multiple", "", "" },
        { "chili lemon sugar soup",                     "invented", "", "" },
        { "coffee",                                     "drink", "", "" },
        { "chair",                                      "not_food", "", "" },
    };

    wstring headers = BuildOpenAiHeaders(apiKey);

    int wrong = 0;
    int totalMs = 0;

    for (const Test& test : tests)
    {
        const string& word = test.word;

        DWORD startMs = GetTickCount();
        HttpResult http = HttpPostJson(kOpenAiHost, kOpenAiPath, headers,
            BuildOpenAiRequestBody(word), 15000);
        DWORD tookMs = GetTickCount() - startMs;
        totalMs += (int)tookMs;

        cout << "\"" << word << "\"  (" << tookMs << " ms)" << endl;

        if (!http.ok)
        {
            cout << "    no reply: " << http.error << endl;
            continue;
        }

        FoodData food;
        string error;
        if (http.status == 200 && ParseOpenAiResponse(http.body, food, error))
        {
            if (food.isFood)
            {
                cout << "    OK  " << food.name << " [" << food.kind << ", " << food.cuisine << ", " << food.cookMethod << "]"
                    << "  canonical=\"" << food.canonical << "\""
                    << "  sweet=" << food.sweet << " salty=" << food.salty
                    << " sour=" << food.sour << " spicy=" << food.spicy;
                if (food.kind == "signature")
                {
                    // the plain dish, so you can see what the details changed
                    cout << "  (plain " << food.baseSweet << "/" << food.baseSalty
                        << "/" << food.baseSour << "/" << food.baseSpicy << ")";
                }
                cout << "  " << food.shape << "  with:";
                for (const string& tag : food.ingredients)
                {
                    cout << " " << tag;
                }
                cout << endl;
            }
            else
            {
                cout << "    REFUSED [" << food.kind << "]  " << RefusalReason(food) << endl;
            }
            cout << "        AI's reason: " << food.reason << endl;

            if (food.kind != test.expect)
            {
                cout << "    ^^^ UNEXPECTED: wanted " << test.expect << endl;
                wrong++;
            }
            else if (!test.expectCuisine.empty() && food.cuisine != test.expectCuisine)
            {
                cout << "    ^^^ UNEXPECTED cuisine: wanted " << test.expectCuisine << endl;
                wrong++;
            }
            else if (!test.expectCanonical.empty() && food.canonical != test.expectCanonical)
            {
                cout << "    ^^^ UNEXPECTED canonical: wanted " << test.expectCanonical << endl;
                wrong++;
            }
            else if (!test.expectMethod.empty() && food.cookMethod != test.expectMethod)
            {
                cout << "    ^^^ UNEXPECTED cook_method: wanted " << test.expectMethod << endl;
                wrong++;
            }
        }
        else
        {
            // Something went wrong: now the raw reply is worth reading.
            cout << "    FAILED status " << http.status << " " << error << endl;
            cout << "    " << http.body << endl;
            wrong++;
        }
    }

    cout << endl << tests.size() << " words, " << wrong << " unexpected, average "
        << totalMs / (int)tests.size() << " ms per word" << endl;
}
