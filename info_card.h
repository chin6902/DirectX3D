/*============================================================================
Contents   :  [info_card.h]

Author     : Chin Qing You
LastUpdate : 2026/12/27
-----------------------------------------------------------------------------

============================================================================*/
#ifndef INFO_CARD_H
#define INFO_CARD_H

#include <vector>
#include "cooking_canvas.h"

struct Ingredient;		
struct Taste;			

constexpr float INGREDIENT_CARD_W = 164.0f;
constexpr float INGREDIENT_CARD_H = 122.0f;
constexpr float BASKET_CARD_H = 122.0f;
constexpr float DISH_CARD_W = 134.0f;
constexpr float DISH_CARD_H = 218.0f;

CanvasColor TasteColor(int taste);

// Coloured numbers under each other, only the tastes it has
void InfoCard_DrawTasteNumbers(const Taste& taste, float right, float y);

void InfoCard_DrawIngredient(const Ingredient& item, float x, float y);				// on the stage: with bars
void InfoCard_DrawBasketItem(const Ingredient& item, float x, float y, float w);	// narrow
void InfoCard_DrawTotal(const std::vector<Ingredient>& items, float x, float y);	// what they make together
void InfoCard_DrawDish(int slot, float x, float y);									// a dish on the rack

#endif
