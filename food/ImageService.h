/*============================================================================
Contents   :  [ImageService.h]

Author     : Chin Qing You
LastUpdate : 2026/12/27
-----------------------------------------------------------------------------

============================================================================*/
#ifndef IMAGE_SERVICE_H
#define IMAGE_SERVICE_H

#include <memory>
#include "FoodData.h"
#include "Ingredient.h"

struct ImageResult
{
    string key;     // the key given to Request()
    string file;    // the finished PNG, "" if it failed
    string error;
};

// Free functions, so the console project can test them without the internet
string DishPictureFile(const string& recipeKey);        // "cache/dish_1a2b3c4d.png"
string DishPicturePrompt(const FoodData& dish, const vector<Ingredient>& items);
string BuildImageRequestBody(const string& prompt);
bool   DecodeBase64(const string& text, string& out);
bool   ParseImageResponse(const string& body, string& png, string& error);

class ImageService
{
public:
    ~ImageService() { Stop(); }

    void Start(const string& apiKey);
    void Stop();                        // returns at once, even while a picture is being made

    void Request(const string& key, const string& prompt);
    bool Poll(ImageResult& out);        // call every frame

private:
    struct Shared;                      // what both threads use
    static void WorkerLoop(shared_ptr<Shared> shared);

    shared_ptr<Shared> m_shared;
};

#endif
