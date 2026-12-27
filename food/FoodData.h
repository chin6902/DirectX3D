/*============================================================================
Contents   :  [FoodData.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/12
-----------------------------------------------------------------------------

============================================================================*/
#pragma once
#include <string>
#include <vector>
#include "json.hpp"

using namespace std;
using json = nlohmann::json;

enum class FoodSource
{
    Cache,     
    AI,        
    Fallback,  
    Generated, 
    Rejected   
};

struct FoodData
{
    string         name;                 
    string         canonical;            
    string         kind   = "not_food";  
    string         reason;               
    string         cookMethod = "fry";
    bool           isFood = false;       
    int            sweet  = 0;           
    int            salty  = 0;           
    int            sour   = 0;           
    int            spicy  = 0;           
    int            baseSweet = 0;
    int            baseSalty = 0;
    int 		   baseSour = 0;
    int 		   baseSpicy = 0;
    vector<string> ingredients;          
    string         cuisine = "other";    
    string         shape  = "plate";
    string         texturePath;          
    FoodSource     source = FoodSource::Rejected;
    string         nameJa;
	string         description;
    int            harmony = 10;
	bool           bad = false;
    vector<int>    icons;
    string         recipe;
    int            badLook = 0;
};


const vector<string>& FoodKinds();        // dish, signature, ingredient, drink, invented, multiple, extra_words, not_food
const vector<string>& IngredientTags();   // garlic, onion, egg, ...
const vector<string>& Cuisines();         // japanese, chinese, ... , other
const vector<string>& CookMethods();      // fry, boil, bake, steam, raw, other 

bool        HasIngredient(const FoodData& f, const string& tag);
const char* RefusalReason(const FoodData& f);  

int         ClampInt(int v, int lo, int hi);
string      CutUtf8(const string& s, size_t maxBytes); 
string      NormalizeKey(const string& word);  
void        SanitizeFood(FoodData& f);         
json        FoodToJson(const FoodData& f);
bool        FoodFromJson(const json& j, FoodData& out);
const char* SourceName(FoodSource s);
