/*============================================================================
Contents   :  [dishmaker.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/26
-----------------------------------------------------------------------------

============================================================================*/
#ifndef DISHMAKER_H
#define DISHMAKER_H

#include "Ingredient.h"

const int kMaxRecipe = 5;       

string RecipeKey(const vector<Ingredient>& items);      // "recipe:beef+chili+salt", the same in any order
string RecipeNames(const vector<Ingredient>& items);    // "Beef, Chili, Salt"
Taste  SumTaste(const vector<Ingredient>& items);

// Decided before cooking, so the player can see it on the basket
enum Risk
{
    kRisk_Safe,
    kRisk_Risky,        // a bad minigame burns it
    kRisk_TooMuch,      // always fails
    kRisk_Max,
};
struct RiskResult
{
    Risk   risk = kRisk_Safe;
    string reason;      // "3 x Chili"
};
RiskResult CheckRisk(const vector<Ingredient>& items);

// Fills in what our code decides. food holds the AI's part (or the offline part).
void     FinishDish(FoodData& food, const vector<Ingredient>& items);
FoodData MakeOfflineDish(const vector<Ingredient>& items);
void     BurnDish(FoodData& food);        // a risky dish after a bad minigame

#endif
