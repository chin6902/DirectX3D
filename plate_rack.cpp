/*============================================================================
Contents   :  [plate_rack.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#include "input_keyboard.h"
#include "texture.h"
#include "sprite.h"

#include <cmath>
#include <cstdio>

#include "config.h"
#include "plate_rack.h"
#include "ingredient_icon.h"
#include "cooking.h"
#include "cooking_canvas.h"
#include "game_battle.h"
#include "BattleRules.h"
#include "FoodData.h"
#include "player_mode.h"
#include "info_card.h"
#include "dish_picture.h"

static constexpr float PLATE_SIZE = 124.0f;
static constexpr float PLATE_GAP = 14.0f;
static constexpr float RACK_RIGHT = 32.0f;
static constexpr float RACK_BOTTOM = 40.0f;
static constexpr float BORDER = 5.0f;
static constexpr float QUALITY_H = 8.0f;
static constexpr float PICTURE_SIZE = 112.0f;
static constexpr float PICTURE_Y = 0.40f;

static int g_TexWhite = TEXTURE_INVALID_ID;

static const DirectX::XMFLOAT3 kQualityColor[kCook_Max] =
{
	{ 0.45f, 0.25f, 0.15f },   // bad: brown
	{ 0.40f, 0.80f, 0.40f },   // good: green
	{ 1.00f, 0.80f, 0.25f },   // perfect: gold
};

// Slot 0 is on the left: the next one to serve
static float PlateX(int i)
{
	const float total = INVENTORY_SIZE * PLATE_SIZE + (INVENTORY_SIZE - 1) * PLATE_GAP;
	return SCREEN_WIDTH - RACK_RIGHT - total + i * (PLATE_SIZE + PLATE_GAP);
}

static float PlateY()
{
	return SCREEN_HEIGHT - RACK_BOTTOM - QUALITY_H - PLATE_SIZE;
}

static int DishCount()
{
	int count = 0;
	while (Battle_IsSlotUsed(count))
	{
		count++;
	}
	return count;
}

void PlateRack_Initialize()
{
	g_TexWhite = Texture_Load(L"assets/textures/white.png", false);
}

void PlateRack_Finalize()
{
	Texture_Release(g_TexWhite);
	g_TexWhite = TEXTURE_INVALID_ID;
}

void PlateRack_Update()
{
	if (PlayerMode_Get() == kInput_Focus)
	{
		return;
	}
	if (InputKeyboard_IsTrigger(KK_F))
	{
		Battle_ServeFront();
	}
}

void PlateRack_Draw()
{
	const float y = PlateY();
	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		const float x = PlateX(i);
		const bool used = Battle_IsSlotUsed(i);
		SpriteDrawParams p;

		if (i == 0 && used)
		{
			p.color = { 1.0f, 0.85f, 0.2f };		// gold: F serves this one
			Sprite_Draw(g_TexWhite, x - BORDER, y - BORDER, PLATE_SIZE + BORDER * 2, PLATE_SIZE + BORDER * 2, p);
		}
		p.color = { 0.13f, 0.15f, 0.19f };
		p.alpha = used ? 1.0f : 0.5f;
		Sprite_Draw(g_TexWhite, x, y, PLATE_SIZE, PLATE_SIZE, p);

		if (used)
		{
			DishPicture_DrawSprite(Battle_GetSlot(i), x + PLATE_SIZE * 0.5f, y + PLATE_SIZE * PICTURE_Y, PICTURE_SIZE);
			p.color = kQualityColor[Battle_GetSlotQuality(i)];
			p.alpha = 1.0f;
			Sprite_Draw(g_TexWhite, x, y + PLATE_SIZE + 2.0f, PLATE_SIZE, QUALITY_H, p);
		}
	}
}

// The dish that is cooking now joins at the back of the queue
static void DrawWaitCircle(float x, float y)
{
	static float angle = 0.0f;
	angle += 0.12f;
	for (int i = 0; i < 10; i++)
	{
		const float a = angle - i * 0.32f;
		const unsigned char alpha = (unsigned char)(255 - i * 24);
		Canvas_Circle(x + cosf(a) * 26.0f, y + sinf(a) * 26.0f, 5.0f, { 255, 190, 60, alpha });
	}
}

void PlateRack_DrawText()
{
	Canvas_Begin(0.0f, 0.0f);
	const float y = PlateY();
	const int count = DishCount();
	if (count > 0)
	{
		Canvas_Text(PlateX(0), y - 34.0f, "[F] serve   [Tab] throw away", { 240, 235, 225 }, 20.0f);
	}

	for (int i = 0; i < count; i++)
	{
		const FoodData& food = Battle_GetSlot(i);
		const float x = PlateX(i);
		Canvas_Text(x + 6.0f, y + PLATE_SIZE - 32.0f, food.name.c_str(), food.bad ? CanvasColor{ 255, 150, 135 } : CanvasColor{ 250, 245, 235 }, 14.0f, PLATE_SIZE - 10.0f);
		if (i == 0)
		{
			Canvas_Text(x + 6.0f, y + 2.0f, "Next", { 255, 215, 60 }, 15.0f);
		}

		if (DishPicture_IsPainting(food))
		{
			Canvas_Text(x + 6.0f, y - 18.0f, "painting...", { 200, 190, 175 }, 13.0f);
		}

		// One number per taste it has, down the right side
		InfoCard_DrawTasteNumbers(TasteOf(food), x + PLATE_SIZE, y + 2.0f);
		if (PlayerMode_Get() == kInput_Inspect)
		{
			InfoCard_DrawDish(i, x - 5.0f, y - 44.0f - DISH_CARD_H);
		}
	}

	if (Cooking_IsActive() && count < INVENTORY_SIZE)
	{
		DrawWaitCircle(PlateX(count) + PLATE_SIZE * 0.5f, y + PLATE_SIZE * 0.42f);
		Canvas_Text(PlateX(count) + 34.0f, y + PLATE_SIZE - 26.0f, "Cooking", { 200, 190, 175 }, 15.0f);
	}
}
