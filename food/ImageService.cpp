/*============================================================================
Contents   :  [ImageService.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/27
-----------------------------------------------------------------------------

============================================================================*/
#include "ImageService.h"
#include "DishMaker.h"          // RecipeNames
#include "FoodFallback.h"       // HashString
#include "OpenAiApi.h"          // kOpenAiHost, BuildOpenAiHeaders
#include "HttpClient.h"

#include <algorithm>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>

static const wchar_t* kImagePath = L"/v1/images/generations";
static const char* kImageModel = "gpt-image-2.6-flare";     // the fast one
static const char* kImageQuality = "low";
static const char* kImageSize = "1024x1024";
static const int   kImageTimeoutMs = 90000;
static const int   kPictureVersion = 4;                     // raise it to draw every dish again

// ============================================================
// The question
// ============================================================
struct ServedRow
{
    const char* method;
    const char* how;
};
static const ServedRow kServed[] =
{
    { "fry",   "stir-fried or deep-fried, golden, on a round white plate" },
    { "boil",  "in light broth in a deep round bowl" },
    { "stew",  "simmered in thick sauce in a small black pot" },
    { "grill", "grilled with dark grill marks on a black iron plate" },
    { "bake",  "baked with a golden crust in an oval baking dish" },
    { "raw",   "fresh and neatly sliced on a flat blue plate" },
};

// The colors around the food, so two pies don't look the same
static const char* const kDishware[] =
{
    "white with a thin blue rim", "deep red", "dark blue with small white dots", "warm yellow",
    "mint green", "black with a gold rim", "brown wood and clay", "light pink with flowers",
};

// What makes a special ingredient easy to see in the dish
struct SpecialRow
{
    const char* name;
    const char* look;
};
static const SpecialRow kSpecials[] =
{
    { "Durian",         "half of its spiky green durian shell holds or crowns the dish" },
    { "Kraken leg",     "a big purple tentacle with suckers curls up out of the dish" },
    { "Mandrake",       "a small sleeping root with a cute face and green leaves on its head sits on top" },
    { "Umeboshi",       "one big wrinkled red pickled plum shines on top" },
    { "Sage herb",      "softly glowing silver-green leaves lie on top" },
    { "Ghost pepper",   "the steam above it has the shape of a small friendly ghost, bright red peppers" },
    { "Moon honey",     "glowing golden honey runs down, with a crescent moon shape in it" },
    { "Mermaid salt",   "sparkling light blue crystals and a pearl on top" },
    { "Dragon meat",    "thick dark red meat with a few dragon scales, small flames burn on it" },
    { "Kirin meat",     "golden meat with a soft holy glow and small swirling clouds" },
    { "Phoenix egg",    "a shining orange egg with a flame-shaped feather in it" },
    { "Thunder ginger", "small yellow lightning sparks jump over it" },
};

string DishPictureFile(const string& recipeKey)
{
    char name[48];
    snprintf(name, sizeof(name), "cache/dish_%08x.png", HashString(recipeKey + "#" + to_string(kPictureVersion)));
    return name;
}

string DishPicturePrompt(const FoodData& dish, const vector<Ingredient>& items)
{
    // The star is the rarest main. Special seasonings show up through kSpecials.
    const Ingredient* star = nullptr;
    string special;
    string crowd;
    for (const Ingredient& item : items)
    {
        if (item.role == kRole_Main && (!star || item.rarity > star->rarity))
        {
            star = &item;
        }

        for (const SpecialRow& row : kSpecials)
        {
            if (item.name == row.name && special.find(row.look) == string::npos)
            {
                special += "Very important, " + item.name + ": " + row.look + ". ";
            }
        }
        const auto same = count_if(items.begin(), items.end(), [&item](const Ingredient& other) { return other.name == item.name; });
        if (same >= 3 && crowd.empty())
        {
            crowd = "There is a ridiculous, funny amount of " + item.name + ": it towers over everything. ";
        }
    }
    const string mainName = star ? star->name : "";

    string how = kServed[0].how;
    for (const ServedRow& row : kServed)
    {
        if (dish.cookMethod == row.method)
        {
            how = row.how;
        }
    }

    // The form knows better than the method how it looks
    string shape = "Served " + how + ". ";
    if (const DishForm* form = FindDishForm(dish.form))
    {
        shape = "It is clearly recognizable as " + string(form->name) + ": " + form->look + ". "
            "Where no color is given, plates, bowls and cloths are " + kDishware[(HashString(dish.recipe) >> 4) % size(kDishware)] + ". ";
    }

    return "One finished, cooked dish as an icon for a cartoon cooking game. "
        "The dish: " + dish.name + ". " + dish.description + " "
        "Cooked from: " + RecipeNames(items) + ". "
        + shape +
        "The " + mainName + " is the star: big and easy to recognize as a part of this dish. "
        + special + crowd +
        "The other ingredients are mixed in as pieces, sauce or topping. "
        "Do not show raw ingredients lying next to each other. "
        "Style: hand-drawn cartoon food, a drawing and not a photo. "
        "Bold dark outlines, slightly rounded shapes, simple soft shading, warm bright colors, "
        "a small white highlight, no realistic fine textures. "
        "Seen from slightly above. "
        "The whole dish is visible and fills the picture. "
        "Only the dish: no text, no hands, no people, no table. Transparent background.";
}

string BuildImageRequestBody(const string& prompt)
{
    json body;
    body["model"] = kImageModel;
    body["prompt"] = prompt;
    body["size"] = kImageSize;
    body["quality"] = kImageQuality;
    body["background"] = "transparent";
    body["output_format"] = "png";
    return body.dump();
}

// ============================================================
// The answer: the PNG comes as text (base64: 4 letters = 3 bytes)
// ============================================================
static int Base64Value(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

bool DecodeBase64(const string& text, string& out)
{
    out.clear();
    out.reserve(text.size() / 4 * 3);
    unsigned int bits = 0;
    int count = 0;
    for (char c : text)
    {
        if (c == '=')
        {
            break;          // only filling at the end
        }
        const int value = Base64Value(c);
        if (value < 0)
        {
            return false;
        }
        bits = (bits << 6) | (unsigned int)value;
        count += 6;
        if (count >= 8)
        {
            count -= 8;
            out += (char)((bits >> count) & 0xFF);
        }
    }
    return !out.empty();
}

bool ParseImageResponse(const string& body, string& png, string& error)
{
    try
    {
        const json reply = json::parse(body);
        if (reply.contains("error"))
        {
            error = reply["error"].value("message", "unknown error");
            return false;
        }
        if (!DecodeBase64(reply.at("data").at(0).at("b64_json").get<string>(), png))
        {
            error = "the picture is not base64";
            return false;
        }
    }
    catch (const exception& e)
    {
        error = string("could not read the reply: ") + e.what();
        return false;
    }

    // Every PNG file starts with these bytes
    if (png.compare(0, 4, "\x89PNG") != 0)
    {
        error = "the reply is not a PNG";
        return false;
    }
    return true;
}

// ============================================================
// The worker
// ============================================================
struct ImageJob
{
    string key;
    string prompt;
};

struct ImageService::Shared
{
    mutex              lock;
    condition_variable wake;
    deque<ImageJob>    jobs;
    deque<ImageResult> results;
    bool               running = true;
    string             apiKey;
};

void ImageService::Start(const string& apiKey)
{
    Stop();
    m_shared = make_shared<Shared>();
    m_shared->apiKey = apiKey;
    thread(&ImageService::WorkerLoop, m_shared).detach();
}

void ImageService::Stop()
{
    if (!m_shared)
    {
        return;
    }
    {
        lock_guard<mutex> guard(m_shared->lock);
        m_shared->running = false;
        m_shared->jobs.clear();
    }
    m_shared->wake.notify_all();
    m_shared.reset();       // the worker keeps its own copy until it is done
}

void ImageService::Request(const string& key, const string& prompt)
{
    if (!m_shared)
    {
        return;
    }
    {
        lock_guard<mutex> guard(m_shared->lock);
        m_shared->jobs.push_back({ key, prompt });
    }
    m_shared->wake.notify_one();
}

bool ImageService::Poll(ImageResult& out)
{
    if (!m_shared)
    {
        return false;
    }
    lock_guard<mutex> guard(m_shared->lock);
    if (m_shared->results.empty())
    {
        return false;
    }
    out = m_shared->results.front();
    m_shared->results.pop_front();
    return true;
}

static bool SaveFile(const string& file, const string& bytes)
{
    error_code ec;
    filesystem::create_directories("cache", ec);

    // Under another name first: a half-written file must never look finished
    const string temp = file + ".tmp";
    {
        ofstream out(temp, ios::binary);
        out.write(bytes.data(), (streamsize)bytes.size());
        if (!out)
        {
            return false;
        }
    }
    filesystem::rename(temp, file, ec);
    return !ec;
}

static ImageResult MakePicture(const ImageJob& job, const string& apiKey)
{
    ImageResult result;
    result.key = job.key;
    if (apiKey.empty())
    {
        result.error = "no API key";
        return result;
    }

    const HttpResult http = HttpPostJson(kOpenAiHost, kImagePath, BuildOpenAiHeaders(apiKey), BuildImageRequestBody(job.prompt), kImageTimeoutMs);
    string png;
    if (!http.ok)
    {
        result.error = http.error;
    }
    else if (ParseImageResponse(http.body, png, result.error))
    {
        const string file = DishPictureFile(job.key);
        if (SaveFile(file, png))
        {
            result.file = file;
        }
        else
        {
            result.error = "could not save " + file;
        }
    }
    return result;
}

void ImageService::WorkerLoop(shared_ptr<Shared> shared)
{
    while (true)
    {
        ImageJob job;
        {
            unique_lock<mutex> guard(shared->lock);
            shared->wake.wait(guard, [&] { return !shared->jobs.empty() || !shared->running; });
            if (!shared->running)
            {
                return;
            }
            job = shared->jobs.front();
            shared->jobs.pop_front();
        }
        const ImageResult result = MakePicture(job, shared->apiKey);     // slow: not while holding the lock
        {
            lock_guard<mutex> guard(shared->lock);
            shared->results.push_back(result);
        }
    }
}
