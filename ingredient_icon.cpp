/*============================================================================
Contents   :  [ingredient_icon.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#include "billboard.h"
#include "sprite.h"
#include "texture.h"

#include "ingredient_icon.h"
#include "Ingredient.h"

using namespace DirectX;

static constexpr int COLUMNS = 8;
static constexpr int ROWS = 5;
static constexpr int CELL = 128;

static int g_TexIcons = TEXTURE_INVALID_ID;

static const XMFLOAT3 kRarityColor[kRarity_Max] =
{
	{ 0.96f, 0.94f, 0.88f },	// common: cream
	{ 0.44f, 0.70f, 1.00f },	// rare: blue
	{ 1.00f, 0.75f, 0.20f },	// legendary: gold
};

void IngredientIcon_Initialize()
{
	g_TexIcons = Texture_Load("ui/ingredients", L"assets/textures/ingredients.png");
}

void IngredientIcon_Finalize()
{
	Texture_Release(g_TexIcons);
}

void IngredientIcon_DrawSprite(int icon, float cx, float cy, float size, const XMFLOAT3& color, float alpha)
{
	SpriteDrawParams p;
	p.color = color;
	p.alpha = alpha;
	Sprite_Draw(g_TexIcons, cx - size * 0.5f, cy - size * 0.5f, size, size,
		(float)(icon % COLUMNS * CELL), (float)(icon / COLUMNS * CELL), CELL, CELL, p);
}

void IngredientIcon_DrawBillboard(int icon, const XMFLOAT3& position, float size, const XMFLOAT4& color)
{
	BillboardDrawParams p;
	p.size = { size, size };
	p.uv_rect = { (float)(icon % COLUMNS) / COLUMNS, (float)(icon / COLUMNS) / ROWS, 1.0f / COLUMNS, 1.0f / ROWS };
	p.color = color;
	Billboard_Draw(g_TexIcons, position, p);
}

XMFLOAT3 IngredientIcon_RarityColor(int rarity)
{
	return kRarityColor[(rarity >= 0 && rarity < kRarity_Max) ? rarity : kRarity_Common];
}

int IngredientIcon_GetTexture()
{
	return g_TexIcons;
}

void IngredientIcon_GetUV(int icon, float* u, float* v, float* w, float* h)
{
	*w = 1.0f / COLUMNS;
	*h = 1.0f / ROWS;
	*u = (float)(icon % COLUMNS) * (*w);
	*v = (float)(icon / COLUMNS) * (*h);
}
