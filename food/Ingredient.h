/*============================================================================
Contents   :  [Ingredient.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#ifndef INGREDIENT_H
#define INGREDIENT_H

#include <random>
#include "BattleRules.h"

enum IngredientRole
{
    kRole_Main,
    kRole_Seasoning,
};

enum Rarity
{
    kRarity_Common,
    kRarity_Rare,
    kRarity_Legendary,
    kRarity_Max,
};

struct Ingredient
{
    string name;
	IngredientRole role = kRole_Seasoning;
	Rarity rarity = kRarity_Common;
    Taste taste;
    string tag;
    int icon = 0;
};

const int kIconMystery = 32;

int IngredientCount();
const Ingredient& GetIngredient(int index);
int FindIngredient(const string& name);

int TasteTotal(const Taste& taste);
int TasteBudget(Rarity rarity);
bool HasMain(const vector<Ingredient>& items);

Ingredient IngredientFromFood(const FoodData& food);

struct DropDirector
{
    int sinceMain = 0;
    int sinceHelp = 0;
};

int PickDrop(DropDirector& director, const Taste& need, mt19937& random);

#endif