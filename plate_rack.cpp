/*============================================================================
Contents   :  [plate_rack.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/09
-----------------------------------------------------------------------------

============================================================================*/
#include "input_keyboard.h"
#include "texture.h"
#include "sprite.h"
#include "config.h"

#include "plate_rack.h"
#include "game_battle.h"
#include "BattleRules.h"
#include "FoodData.h"
#include "player_mode.h"

static constexpr float PLATE_SIZE = 110.0f;
static constexpr float PLATE_GAP = 18.0f;
static constexpr float RACK_BOTTOM = 28.0f;    
static constexpr float BORDER = 6.0f;     
static constexpr float QUALITY_H = 8.0f;     

static int  g_TexWhite = TEXTURE_INVALID_ID;
static bool g_Selected[INVENTORY_SIZE] = {};

static const DirectX::XMFLOAT3 kTasteColor[TASTE_COUNT] =
{
	{ 1.00f, 0.55f, 0.75f },   // sweet: pink
	{ 0.75f, 0.85f, 0.95f },   // salty: pale blue
	{ 0.95f, 0.90f, 0.35f },   // sour:  yellow
	{ 0.95f, 0.35f, 0.25f },   // spicy: red
};

static const DirectX::XMFLOAT3 kQualityColor[kCook_Max] =
{
	{ 0.45f, 0.25f, 0.15f },   // burnt: brown
	{ 0.40f, 0.80f, 0.40f },   // good: green
	{ 1.00f, 0.80f, 0.25f },   // perfect: gold
};

static float PlateX(int i)
{
	const float total = INVENTORY_SIZE * PLATE_SIZE + (INVENTORY_SIZE - 1) * PLATE_GAP;
	return (SCREEN_WIDTH - total) * 0.5f + i * (PLATE_SIZE + PLATE_GAP);
}

static float PlateY()
{
	return SCREEN_HEIGHT - RACK_BOTTOM - QUALITY_H - PLATE_SIZE;
}

static int CountSelected()
{
	int count = 0;
	for (bool s : g_Selected)
	{
		if (s) count++;
	}
	return count;
}

void PlateRack_Initialize()
{
	g_TexWhite = Texture_Load(L"assets/textures/white.png", false);
	for (bool& s : g_Selected)
	{
		s = false;
	}
}

void PlateRack_Finalize()
{
	Texture_Release(g_TexWhite);
	g_TexWhite = TEXTURE_INVALID_ID;
}

void PlateRack_Update()
{
	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		if (!Battle_IsSlotUsed(i))
		{
			g_Selected[i] = false;
		}
	}

	if (PlayerMode_Get() == kInput_Focus)
	{
		return;		
	}

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		if (!InputKeyboard_IsTrigger(static_cast<Keyboard_Keys>(KK_D1 + i)) || !Battle_IsSlotUsed(i))
		{
			continue;
		}
		if (g_Selected[i])
		{
			g_Selected[i] = false;
		}
		else if (CountSelected() < MAX_SERVE)
		{
			g_Selected[i] = true;
		}
	}

	if (InputKeyboard_IsTrigger(KK_F))
	{
		PlateRack_Serve();
	}
}

bool PlateRack_IsSelected(int slot)
{
	return slot >= 0 && slot < INVENTORY_SIZE && g_Selected[slot];
}

int PlateRack_GetSelected(int slots[])
{
	int count = 0;
	for (int i = 0; i < INVENTORY_SIZE && count < MAX_SERVE; i++)
	{
		if (g_Selected[i] && Battle_IsSlotUsed(i))
		{
			slots[count++] = i;
		}
	}
	return count;
}

bool PlateRack_Serve()
{
	int slots[MAX_SERVE];
	const int count = PlateRack_GetSelected(slots);
	if (count == 0 || !Battle_Serve(slots, count))
	{
		return false;
	}
	for (bool& s : g_Selected)
	{
		s = false;
	}
	return true;
}

void PlateRack_Draw()
{
	const float y = PlateY();

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		const float x = PlateX(i);
		SpriteDrawParams p;

		if (g_Selected[i])
		{
			p.color = { 1.0f, 0.85f, 0.2f };
			Sprite_Draw(g_TexWhite, x - BORDER, y - BORDER, PLATE_SIZE + BORDER * 2, PLATE_SIZE + BORDER * 2, p);
		}

		if (!Battle_IsSlotUsed(i))
		{
			p.color = { 0.3f, 0.3f, 0.3f };
			p.alpha = 0.45f;
			Sprite_Draw(g_TexWhite, x, y, PLATE_SIZE, PLATE_SIZE, p);
			continue;
		}

		const FoodData& food = Battle_GetSlot(i);
		const int taste = StrongestTaste(food);
		p.color = (taste >= 0) ? kTasteColor[taste] : DirectX::XMFLOAT3{ 0.85f, 0.85f, 0.85f };
		p.alpha = 1.0f;
		Sprite_Draw(g_TexWhite, x, y, PLATE_SIZE, PLATE_SIZE, p);

		// Cook quality strip.
		p.color = kQualityColor[Battle_GetSlotQuality(i)];
		Sprite_Draw(g_TexWhite, x, y + PLATE_SIZE + 2.0f, PLATE_SIZE, QUALITY_H, p);
	}
}

#ifdef _DEBUG
#include "imgui.h"

void PlateRack_DrawNames()
{
	ImDrawList* dl = ImGui::GetForegroundDrawList();
	const ImVec2 screen = ImGui::GetIO().DisplaySize;

	const float sx = screen.x / SCREEN_WIDTH;
	const float sy = screen.y / SCREEN_HEIGHT;
	const float font = ImGui::GetFontSize();

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		const float x = PlateX(i) * sx;
		const float y = PlateY() * sy;
		const float w = PLATE_SIZE * sx;

		// The key number 
		char key[4];
		snprintf(key, sizeof(key), "%d", i + 1);
		dl->AddText(ImVec2(x + 4.0f, y - font * 1.2f), IM_COL32(220, 220, 220, 255), key);

		if (!Battle_IsSlotUsed(i))
		{
			continue;
		}

		// The dish name
		const FoodData& food = Battle_GetSlot(i);
		dl->AddText(ImGui::GetFont(), font, ImVec2(x + 6.0f, y + 6.0f), IM_COL32(20, 20, 20, 255),
			food.name.c_str(), nullptr, w - 12.0f);

		// Quality and tier
		char line[64];
		snprintf(line, sizeof(line), "%s%s", CookQualityName(Battle_GetSlotQuality(i)),
			food.kind == "signature" ? " *" : food.kind == "ingredient" ? " (ing.)" : "");
		dl->AddText(ImVec2(x + 6.0f, y + PLATE_SIZE * sy - font * 1.3f), IM_COL32(40, 40, 40, 255), line);
	}
}

#else

void PlateRack_DrawNames() {}

#endif