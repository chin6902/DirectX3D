/*============================================================================
Contents   :  [basket.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#include "input_keyboard.h"
#include "texture.h"
#include "sprite.h"

#include <string>
#include <vector>

#include "basket.h"
#include "config.h"
#include "ingredient_icon.h"
#include "cooking_canvas.h"
#include "player_mode.h"
#include "Ingredient.h"

static constexpr float SLOT = 84.0f;
static constexpr float GAP = 8.0f;
static constexpr float LEFT = 32.0f;
static constexpr float TOP = SCREEN_HEIGHT - 32.0f - SLOT;
static constexpr float BORDER = 4.0f;

struct BasketSlot
{
	Ingredient item;
	bool       picked = false;
};

static std::vector<BasketSlot> g_Slots;		// the oldest first
static int         g_TexWhite = TEXTURE_INVALID_ID;

void Basket_Initialize()
{
	g_Slots.clear();
	g_TexWhite = Texture_Load(L"assets/textures/white.png", false);
}

void Basket_Finalize()
{
	g_Slots.clear();
	Texture_Release(g_TexWhite);
}

void Basket_Update(float /*real_delta_time*/)
{

	if (PlayerMode_Get() == kInput_Focus)
	{
		return;		// the keys belong to the text box
	}

	for (int i = 0; i < (int)g_Slots.size(); i++)
	{
		if (InputKeyboard_IsTrigger(static_cast<Keyboard_Keys>(KK_D1 + i)))
		{
			g_Slots[i].picked = !g_Slots[i].picked;
		}
	}
}

bool Basket_Add(const Ingredient& item, Ingredient* pushed)
{
	const bool full = (int)g_Slots.size() >= BASKET_SIZE;
	if (full)
	{
		*pushed = g_Slots.front().item;
		g_Slots.erase(g_Slots.begin());
	}
	g_Slots.push_back({ item, false });
	return full;
}

int Basket_GetCount()
{
	return (int)g_Slots.size();
}

void Basket_Draw()
{
	SpriteDrawParams p;
	for (int i = 0; i < BASKET_SIZE; i++)
	{
		const float x = LEFT + i * (SLOT + GAP);
		const bool used = i < (int)g_Slots.size();

		// Border: gold = picked, otherwise the rarity
		if (used)
		{
			p.color = g_Slots[i].picked ? DirectX::XMFLOAT3{ 1.0f, 0.85f, 0.2f } : IngredientIcon_RarityColor(g_Slots[i].item.rarity);
			p.alpha = g_Slots[i].picked ? 1.0f : 0.6f;
			Sprite_Draw(g_TexWhite, x - BORDER, TOP - BORDER, SLOT + BORDER * 2.0f, SLOT + BORDER * 2.0f, p);
		}
		p.color = { 0.13f, 0.15f, 0.19f };
		p.alpha = used ? 1.0f : 0.5f;
		Sprite_Draw(g_TexWhite, x, TOP, SLOT, SLOT, p);

		if (used)
		{
			IngredientIcon_DrawSprite(g_Slots[i].item.icon, x + SLOT * 0.5f, TOP + SLOT * 0.44f, SLOT * 0.72f);
		}
	}
}

void Basket_DrawText()
{
	Canvas_Begin(0.0f, 0.0f);

	for (int i = 0; i < (int)g_Slots.size(); i++)
	{
		const float x = LEFT + i * (SLOT + GAP);
		const char key[2] = { (char)('1' + i), '\0' };
		Canvas_Text(x + 5.0f, TOP + 2.0f, key, g_Slots[i].picked ? CanvasColor{ 255, 215, 60 } : CanvasColor{ 160, 165, 175 }, 16.0f);
		Canvas_Text(x + 5.0f, TOP + SLOT - 18.0f, g_Slots[i].item.name.c_str(), { 245, 240, 230 }, 13.0f);
	}
}
