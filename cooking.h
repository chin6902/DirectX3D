/*============================================================================
Contents   :  [cooking.h]

Author     : Chin Qing You
LastUpdate : 2026/12/10
-----------------------------------------------------------------------------

============================================================================*/
#ifndef COOKING_H
#define COOKING_H

#include <vector>

struct Ingredient;
struct FoodData;

void Cooking_Initialize();
void Cooking_Finalize();

bool Cooking_Start(const std::vector<Ingredient>& items);
void Cooking_Update(float real_delta_time);
void Cooking_Cancel();
bool Cooking_IsActive();
bool Cooking_IsPlating();					// the minigame is over, the dish waits for its picture
bool Cooking_IsCooking();
bool Cooking_IsWaitingForAI();
const char* Cooking_GetIngredientNames();	// "Beef, Chili, Salt", while it cooks
const FoodData* Cooking_GetFinished();		// the dish that was just cooked, nullptr: cancelled

void Cooking_DrawUI();

#endif
