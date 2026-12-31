/*============================================================================
Contents   :  [info_card.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/27
-----------------------------------------------------------------------------

============================================================================*/
#include <cstdio>
#include <DirectXMath.h>

#include "info_card.h"
#include "ingredient_icon.h"
#include "game_battle.h"
#include "BattleRules.h"
#include "DishMaker.h"

using namespace DirectX;

static const CanvasColor kCardColor = { 20, 24, 30, 230 };
static const CanvasColor kWhite = { 250, 245, 235 };
static const CanvasColor kSoft = { 200, 190, 175 };
static const CanvasColor kMainColor = { 242, 196, 109 };
static const CanvasColor kOk = { 130, 220, 130 };
static const CanvasColor kLow = { 255, 130, 110 };

static const CanvasColor kTasteColor[TASTE_COUNT] =
{
	{ 245, 140, 190 },		// sweet: pink
	{ 140, 185, 240 },		// salty: blue
	{ 235, 215, 80 },		// sour: yellow
	{ 245, 100, 80 },		// spicy: red
};

CanvasColor TasteColor(int taste)
{
	return (taste >= 0 && taste < TASTE_COUNT) ? kTasteColor[taste] : kWhite;
}

static CanvasColor RarityColor(const Ingredient& item)
{
	const XMFLOAT3 c = IngredientIcon_RarityColor(item.rarity);
	return { (unsigned char)(c.x * 255), (unsigned char)(c.y * 255), (unsigned char)(c.z * 255) };
}

void InfoCard_DrawTasteNumbers(const Taste& taste, float right, float y)
{
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (taste.value[k] > 0)
		{
			char value[8];
			snprintf(value, sizeof(value), "%d", taste.value[k]);
			Canvas_Text(right - (taste.value[k] >= 10 ? 21.0f : 13.0f), y, value, kTasteColor[k], 17.0f);
			y += 18.0f;
		}
	}
}

void InfoCard_DrawIngredient(const Ingredient& item, float x, float y)
{
	Canvas_Begin(x, y);
	Canvas_Panel(INGREDIENT_CARD_W, INGREDIENT_CARD_H, kCardColor, RarityColor(item));
	Canvas_Text(10.0f, 6.0f, item.name.c_str(), kWhite, 19.0f);
	Canvas_Text(10.0f, 27.0f, item.role == kRole_Main ? "Main ingredient" : "Seasoning", item.role == kRole_Main ? kMainColor : kSoft, 14.0f);

	for (int k = 0; k < TASTE_COUNT; k++)
	{
		const float row = 48.0f + k * 17.0f;
		char value[8];
		snprintf(value, sizeof(value), "%d", item.taste.value[k]);
		Canvas_Text(10.0f, row - 2.0f, TasteName(k), kSoft, 14.0f);
		Canvas_Bar(54.0f, row + 3.0f, 80.0f, 8.0f, item.taste.value[k] / 5.0f, kTasteColor[k]);
		Canvas_Text(142.0f, row - 2.0f, value, kWhite, 14.0f);
	}
	Canvas_Begin(0.0f, 0.0f);
}

void InfoCard_DrawBasketItem(const Ingredient& item, float x, float y, float w)
{
	Canvas_Begin(x, y);
	Canvas_Panel(w, BASKET_CARD_H, kCardColor, RarityColor(item));
	Canvas_Text(7.0f, 5.0f, item.name.c_str(), kWhite, 14.0f, w - 10.0f);
	Canvas_Text(7.0f, 36.0f, item.role == kRole_Main ? "Main" : "Seasoning", item.role == kRole_Main ? kMainColor : kSoft, 13.0f);

	float row = 53.0f;
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (item.taste.value[k] > 0)
		{
			char text[24];
			snprintf(text, sizeof(text), "%s %d", TasteName(k), item.taste.value[k]);
			Canvas_Text(7.0f, row, text, kTasteColor[k], 15.0f);
			row += 16.0f;
		}
	}
	Canvas_Begin(0.0f, 0.0f);
}

void InfoCard_DrawTotal(const std::vector<Ingredient>& items, float x, float y)
{
	const Taste sum = SumTaste(items);
	Canvas_Begin(x, y);
	Canvas_Panel(452.0f, 30.0f, kCardColor, kSoft);
	Canvas_Text(10.0f, 6.0f, "Together:", kWhite, 17.0f);
	float tx = 92.0f;
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (sum.value[k] > 0)
		{
			char text[24];
			snprintf(text, sizeof(text), "%s %d", TasteName(k), sum.value[k]);
			Canvas_Text(tx, 6.0f, text, kTasteColor[k], 17.0f);
			tx += 76.0f;
		}
	}
	Canvas_Begin(0.0f, 0.0f);
}

void InfoCard_DrawDish(int slot, float x, float y)
{
	const FoodData& dish = Battle_GetSlot(slot);
	const CookQuality quality = Battle_GetSlotQuality(slot);
	const float wrap = DISH_CARD_W - 14.0f;
	char text[64];

	Canvas_Begin(x, y);
	Canvas_Panel(DISH_CARD_W, DISH_CARD_H, kCardColor, dish.bad ? kLow : kMainColor);
	Canvas_Text(8.0f, 6.0f, dish.name.c_str(), kWhite, 16.0f, wrap);
	if (dish.bad)
	{
		Canvas_Text(8.0f, 46.0f, "Can't be eaten", kLow, 14.0f, wrap);
		Canvas_Text(8.0f, 68.0f, dish.reason.c_str(), kSoft, 14.0f, wrap);
		Canvas_Begin(0.0f, 0.0f);
		return;
	}
	Canvas_Text(8.0f, 56.0f, dish.nameJa.c_str(), kSoft, 13.0f, wrap);

	snprintf(text, sizeof(text), "%s x%.1f", CookQualityName(quality), CookMultiplier(quality));
	Canvas_Text(8.0f, 88.0f, text, quality == kCook_Perfect ? kMainColor : kSoft, 15.0f);
	if (HarmonyMultiplier(dish.harmony) > 1.0f)
	{
		Canvas_Text(DISH_CARD_W - 44.0f, 88.0f, "Yum!", kOk, 15.0f);
	}

	// Every taste. Where the order's need is known: is it enough?
	const Taste taste = TasteOf(dish);
	const Order& order = Battle_GetOrder();
	const Taste& need = order.need;
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		const float row = 110.0f + k * 26.0f;
		const bool asked = need.value[k] > 0 && Battle_IsTasteKnown(k);
		const bool avoided = (k == order.avoid);
		if (avoided)
		{
			snprintf(text, sizeof(text), "%d max %d", taste.value[k], AVOID_FROM - 1);
		}
		else if (asked)
		{
			snprintf(text, sizeof(text), "%d / %d", taste.value[k], need.value[k]);
		}
		else
		{
			snprintf(text, sizeof(text), "%d", taste.value[k]);
		}
		Canvas_Text(8.0f, row, TasteName(k), kTasteColor[k], 14.0f);
		const bool fine = avoided ? taste.value[k] < AVOID_FROM : taste.value[k] >= need.value[k];
		Canvas_Text(DISH_CARD_W - (avoided ? 58.0f : asked ? 50.0f : 22.0f), row, text, (asked || avoided) ? (fine ? kOk : kLow) : kWhite, 14.0f);
		Canvas_Bar(8.0f, row + 17.0f, DISH_CARD_W - 16.0f, 5.0f, taste.value[k] / 10.0f, kTasteColor[k]);
	}
	Canvas_Begin(0.0f, 0.0f);
}
