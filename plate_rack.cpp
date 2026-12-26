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

static constexpr float PLATE_SIZE = 124.0f;
static constexpr float PLATE_GAP = 14.0f;
static constexpr float RACK_RIGHT = 32.0f;
static constexpr float RACK_BOTTOM = 40.0f;
static constexpr float BORDER = 5.0f;
static constexpr float QUALITY_H = 8.0f;

static int g_TexWhite = TEXTURE_INVALID_ID;

static const CanvasColor kTasteColor[TASTE_COUNT] =
{
	{ 245, 140, 190 },		// sweet: pink
	{ 140, 185, 240 },		// salty: blue
	{ 235, 215, 80 },		// sour: yellow
	{ 245, 100, 80 },		// spicy: red
};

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

// Up to 5 pictures in a small heap on the plate
static void DrawFood(const FoodData& food, float x, float y)
{
	static const float kHeap[5][2] = { { 0.0f, -8.0f },{ -18.0f, 2.0f },{ 18.0f, 2.0f },{ -9.0f, 14.0f },{ 10.0f, 15.0f } };

	const float cx = x + PLATE_SIZE * 0.5f, cy = y + PLATE_SIZE * 0.40f;
	const DirectX::XMFLOAT3 plate = food.bad ? DirectX::XMFLOAT3{ 0.45f, 0.25f, 0.55f } : DirectX::XMFLOAT3{ 1.0f, 1.0f, 1.0f };
	const DirectX::XMFLOAT3 tint = food.bad ? DirectX::XMFLOAT3{ 0.30f, 0.22f, 0.32f } : DirectX::XMFLOAT3{ 1.0f, 1.0f, 1.0f };

	IngredientIcon_DrawSprite(kIconPlateMain, cx, cy, PLATE_SIZE * 0.72f, plate);
	for (size_t i = 0; i < food.icons.size() && i < 5; i++)
	{
		IngredientIcon_DrawSprite(food.icons[i], cx + kHeap[i][0], cy + kHeap[i][1], PLATE_SIZE * 0.32f, tint);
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
			DrawFood(Battle_GetSlot(i), x, y);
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

		// One number per taste it has, down the right side
		const Taste t = TasteOf(food);
		float ty = y + 2.0f;
		for (int k = 0; k < TASTE_COUNT; k++)
		{
			if (t.value[k] > 0)
			{
				char value[8];
				snprintf(value, sizeof(value), "%d", t.value[k]);
				Canvas_Text(x + PLATE_SIZE - (t.value[k] >= 10 ? 21.0f : 13.0f), ty, value, kTasteColor[k], 17.0f);
				ty += 18.0f;
			}
		}
	}

	if (Cooking_IsActive() && count < INVENTORY_SIZE)
	{
		DrawWaitCircle(PlateX(count) + PLATE_SIZE * 0.5f, y + PLATE_SIZE * 0.42f);
		Canvas_Text(PlateX(count) + 34.0f, y + PLATE_SIZE - 26.0f, "Cooking", { 200, 190, 175 }, 15.0f);
	}
}
