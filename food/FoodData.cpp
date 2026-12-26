/*============================================================================
Contents   :  [FoodData.cpp]
              
Author     : Chin Qing You
LastUpdate : 2026/04/15
-----------------------------------------------------------------------------

============================================================================*/
#include "FoodData.h"
#include <cctype>

const vector<string>& FoodKinds()
{
    static const vector<string> kinds =
    {
        "dish",         
        "signature",    
        "ingredient",   
        "drink",        
        "invented",     
        "multiple",     
        "extra_words",  
        "not_food"      
    };
    return kinds;
}

const vector<string>& IngredientTags()
{
    static const vector<string> tags =
    {
        "garlic", "onion", "egg", "cheese", "milk", "rice",
        "noodles", "bread", "pork", "beef", "chicken", "seafood",
        "tofu", "tomato", "potato", "chili", "fruit", "chocolate",
        "meat","vegetable"
    };
    return tags;
}

const vector<string>& Cuisines()
{
    static const vector<string> cuisines =
    {
        "japanese", "chinese", "korean", "southeast_asian",
        "indian", "italian", "french", "american",
        "other"
    };
    return cuisines;
}

const vector<string>& CookMethods()
{
    static const vector<string> methods =
    {
        "fry", 
        "boil", 
        "stew", 
        "grill",
        "bake",
        "raw"
    };
    return methods;
}

static bool Contains(const vector<string>& list, const string& s)
{
    for (const string& item : list)
    {
        if (item == s)
        {
            return true;
        }
    }
    return false;
}

bool HasIngredient(const FoodData& f, const string& tag)
{
    return Contains(f.ingredients, tag);
}

int ClampInt(int v, int lo, int hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

string NormalizeKey(const string& word)
{
    string out;
    bool lastWasSpace = true;   

    for (unsigned char c : word)
    {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
        {
            if (!lastWasSpace)
            {
                out += ' ';
            }
            lastWasSpace = true;
            continue;
        }

        if (c < 0x80)
        {
            out += (char)tolower(c);
        }
        else
        {
            out += (char)c;
        }
        lastWasSpace = false;
    }

    if (!out.empty() && out.back() == ' ')
    {
        out.pop_back();
    }
    return out;
}

// Shortens a UTF-8 string to at most maxBytes WITHOUT cutting a character in half.
string CutUtf8(const string& s, size_t maxBytes)
{
    if (s.size() <= maxBytes)
    {
        return s;
    }

    size_t cut = maxBytes;
    while (cut > 0 && (unsigned char)s[cut] >= 128 && (unsigned char)s[cut] <= 191)
    {
        cut--;
    }
    return s.substr(0, cut);
}

static const int kIngredientMaxTaste = 3; // an ingredient tops up a taste, it never carries a serve
static const int kSignatureRange = 2;     // a signature moves each taste at most this far from the plain dish

void SanitizeFood(FoodData& f)
{
    const vector<string> shapes = { "bowl", "plate", "sphere", "stick", "block", "cup" };
    if (!Contains(shapes, f.shape))
    {
        f.shape = "plate";
    }

    f.name = CutUtf8(f.name, 60);
    f.reason = CutUtf8(f.reason, 120);
	f.nameJa = CutUtf8(f.nameJa, 60);
	f.description = CutUtf8(f.description, 160);
	f.harmony = ClampInt(f.harmony, 0, 20);

    if (!Contains(FoodKinds(), f.kind) && f.kind != "offline")
    {
        f.kind = "not_food";
    }

    f.isFood = (f.kind == "dish" || f.kind == "signature" || f.kind == "ingredient");

    int* tastes[] = { &f.sweet,     &f.salty,     &f.sour,     &f.spicy };
    int* bases[] = { &f.baseSweet, &f.baseSalty, &f.baseSour, &f.baseSpicy };

    for (int i = 0; i < 4; i++)
    {
        int& taste = *tastes[i];
        int& base = *bases[i];

        taste = ClampInt(taste, 0, 10);
        base = ClampInt(base, 0, 10);

        if (f.kind == "signature")
        {
            taste = ClampInt(taste, base - kSignatureRange, base + kSignatureRange);
        }
        else
        {
            if (f.kind == "ingredient")
            {
                taste = ClampInt(taste, 0, kIngredientMaxTaste);
            }
            base = taste;   
        }
    }

    f.canonical = CutUtf8(NormalizeKey(f.canonical), 60);
    if (f.isFood && f.canonical.empty())
    {
        f.canonical = CutUtf8(NormalizeKey(f.name), 60);   
    }

    // Keep only known tags, no duplicates, at most 8.
    vector<string> clean;
    for (const string& tag : f.ingredients)
    {
        if (Contains(IngredientTags(), tag) && !Contains(clean, tag) && clean.size() < 8)
        {
            clean.push_back(tag);
        }
    }
    f.ingredients = clean;

    // Unknown genre -> "other".
    if (!Contains(Cuisines(), f.cuisine))
    {
        f.cuisine = "other";
    }

    if (!Contains(CookMethods(), f.cookMethod))
    {
        f.cookMethod = CookMethods().front();
    }

    // Something that can't be served has no stats at all
    if (!f.isFood)
    {
        f.sweet = 0;
        f.salty = 0;
        f.sour = 0;
        f.spicy = 0;
        f.baseSweet = 0;
        f.baseSalty = 0;
        f.baseSour = 0;
        f.baseSpicy = 0;
        f.ingredients.clear();
        f.cuisine = "other";
        f.canonical.clear();   
    }
}

json FoodToJson(const FoodData& f)
{
    json j;
    j["name"] = f.name;
    j["kind"] = f.kind;
    j["reason"] = f.reason;
    j["sweet"] = f.sweet;
    j["salty"] = f.salty;
    j["sour"] = f.sour;
    j["spicy"] = f.spicy;
    j["canonical"] = f.canonical;
    j["base_sweet"] = f.baseSweet;
    j["base_salty"] = f.baseSalty;
    j["base_sour"] = f.baseSour;
    j["base_spicy"] = f.baseSpicy;
    j["ingredients"] = f.ingredients;       
    j["cuisine"] = f.cuisine;
	j["cook_method"] = f.cookMethod; 
    j["shape"] = f.shape;
    j["texture"] = f.texturePath;
    j["name_ja"] = f.nameJa;
    j["description"] = f.description;
    j["harmony"] = f.harmony;
    return j;
}

bool FoodFromJson(const json& j, FoodData& out)
{
    try
    {
        if (!j.is_object())
        {
            return false;
        }
        out.name = j.value("name", "");
        out.kind = j.value("kind", "not_food");
        out.reason = j.value("reason", "");
        out.sweet = j.value("sweet", 0);
        out.salty = j.value("salty", 0);
        out.sour = j.value("sour", 0);
        out.spicy = j.value("spicy", 0);
        out.baseSweet = j.value("base_sweet", out.sweet);
        out.baseSalty = j.value("base_salty", out.salty);
        out.baseSour = j.value("base_sour", out.sour);
        out.baseSpicy = j.value("base_spicy", out.spicy);
        out.canonical = j.value("canonical", "");
        out.shape = j.value("shape", "plate");
        out.texturePath = j.value("texture", "");
        out.cuisine = j.value("cuisine", "other");
        out.cookMethod = j.value("cook_method", "fry");
        out.nameJa = j.value("name_ja", "");
        out.description = j.value("description", "");
        out.harmony = j.value("harmony", 10);

        out.ingredients.clear();
        if (j.contains("ingredients") && j["ingredients"].is_array())
        {
            for (const json& tag : j["ingredients"])
            {
                if (tag.is_string())
                {
                    out.ingredients.push_back(tag.get<string>());
                }
            }
        }

        SanitizeFood(out);
        return true;
    }
    catch (const json::exception&)
    {
        return false;
    }
}

const char* RefusalReason(const FoodData& f)
{
    if (f.kind == "drink")       return "That's a drink. Type an ingredient!";
    if (f.kind == "invented")    return "No such thing. Try a real or a mythical ingredient.";
    if (f.kind == "multiple")    return "One ingredient at a time!";
    if (f.kind == "extra_words") return "No hype words. Just the ingredient!";
    if (f.kind == "not_food")    return "That's not food!";
    if (f.kind == "offline")     return "The AI chef can't be reached.";
    return "";
}

const char* SourceName(FoodSource s)
{
    switch (s)
    {
    case FoodSource::Cache:     return "CACHE";
    case FoodSource::AI:        return "AI";
    case FoodSource::Fallback:  return "FALLBACK";
    case FoodSource::Generated: return "GENERATED";
    case FoodSource::Rejected:  return "REJECTED";
    }
    return "?";
}
