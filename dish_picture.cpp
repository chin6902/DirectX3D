/*============================================================================
Contents   :  [dish_picture.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/27
-----------------------------------------------------------------------------

============================================================================*/
#include "texture.h"
#include "sprite.h"
#include "billboard.h"

#include <algorithm>
#include <filesystem>
#include <iterator>
#include <set>
#include <string>
#include <unordered_map>

#include "dish_picture.h"
#include "ingredient_icon.h"
#include "cooking_canvas.h"
#include "AIService.h"			// LoadApiKey
#include "BattleRules.h"
#include "ImageService.h"

using namespace DirectX;

// dishes.png: 4 x 4 cells
static constexpr int COLUMNS = 4;
static constexpr int CELL = 256;
static constexpr int CELL_FRONT = 6;		// the front half of a plate = its cell + 6
static constexpr int CELL_SAUCE = 12;		// white: we colour it
static constexpr int CELL_BAD = 13;			// 3 bad dishes

// The plate for each cooking method, in the order of the cells
static const char* const kPlates[] = { "fry", "boil", "stew", "grill", "bake", "raw" };

// These are bottles and jars: they become the sauce, nobody serves the bottle
static const int kBottles[] = { 11, 12, 13, 14, 16, 26, 27 };

static const XMFLOAT3 kSauceColor[TASTE_COUNT] =
{
	{ 1.00f, 0.55f, 0.72f },	// sweet
	{ 0.62f, 0.78f, 1.00f },	// salty
	{ 1.00f, 0.86f, 0.25f },	// sour
	{ 1.00f, 0.33f, 0.22f },	// spicy
};

// Where the other ingredients lie, as a share of the size. The back ones first.
struct Spot
{
	float x;
	float y;
	float size;
};
static const Spot kSpots[] =
{
	{ -0.17f, -0.17f, 0.30f },
	{ 0.18f, -0.17f, 0.30f },
	{ -0.25f, -0.04f, 0.34f },
	{ 0.25f, -0.04f, 0.34f },
};
static const Spot kMainSpot = { 0.0f, -0.05f, 0.60f };

static int          g_TexDishes = TEXTURE_INVALID_ID;
static ImageService g_Service;
static std::unordered_map<std::string, int> g_Pictures;		// recipe -> the AI's picture
static std::set<std::string> g_Painting;

// One piece of the picture. Sprite and card draw the same pieces.
struct Piece
{
	int      texture;
	float    x, y, size;				// the middle, on the screen
	float    u, v, w, h;				// which part of the texture, 0..1
	XMFLOAT3 color;
};

static Piece FromSheet(int cell, float cx, float cy, float size, const XMFLOAT3& color = { 1.0f, 1.0f, 1.0f })
{
	const float part = 1.0f / COLUMNS;
	return { g_TexDishes, cx, cy, size, (cell % COLUMNS) * part, (cell / COLUMNS) * part, part, part, color };
}

static bool IsBottle(int icon)
{
	return std::find(std::begin(kBottles), std::end(kBottles), icon) != std::end(kBottles);
}

static bool IsMain(int icon)
{
	return icon < IngredientCount() && GetIngredient(icon).role == kRole_Main;
}

// The first main. A typed ingredient has no row, so then it is simply the first one.
static int FindMain(const FoodData& dish)
{
	for (int icon : dish.icons)
	{
		if (IsMain(icon))
		{
			return icon;
		}
	}
	return dish.icons.empty() ? kIconMystery : dish.icons.front();
}

static int PlateOf(const FoodData& dish)
{
	for (int i = 0; i < (int)std::size(kPlates); i++)
	{
		if (dish.cookMethod == kPlates[i])
		{
			return i;
		}
	}
	return 0;
}

static int FindPicture(const FoodData& dish)
{
	const auto it = g_Pictures.find(dish.recipe);
	return (it != g_Pictures.end()) ? it->second : TEXTURE_INVALID_ID;
}

static std::vector<Piece> BuildPieces(const FoodData& dish, float cx, float cy, float size)
{
	std::vector<Piece> pieces;
	if (dish.bad)
	{
		pieces.push_back(FromSheet(CELL_BAD + dish.badLook, cx, cy, size));
		return pieces;
	}

	const int picture = FindPicture(dish);
	if (picture != TEXTURE_INVALID_ID)
	{
		pieces.push_back({ picture, cx, cy, size, 0.0f, 0.0f, 1.0f, 1.0f,{ 1.0f, 1.0f, 1.0f } });
		return pieces;
	}

	// Back to front: plate, sauce, the others, the main, the front of the plate
	const int plate = PlateOf(dish);
	pieces.push_back(FromSheet(plate, cx, cy, size));

	const int taste = StrongestTaste(dish);
	if (taste >= 0)
	{
		pieces.push_back(FromSheet(CELL_SAUCE, cx, cy, size, kSauceColor[taste]));
	}

	const auto addIcon = [&](int icon, const Spot& spot)
		{
			Piece p{ IngredientIcon_GetTexture(), cx + spot.x * size, cy + spot.y * size, spot.size * size };
			IngredientIcon_GetUV(icon, &p.u, &p.v, &p.w, &p.h);
			p.color = { 1.0f, 1.0f, 1.0f };
			pieces.push_back(p);
		};

	const int main = FindMain(dish);
	bool mainSkipped = false;
	int spot = 0;
	for (int icon : dish.icons)
	{
		if (icon == main && !mainSkipped)
		{
			mainSkipped = true;		// it gets its own place. A second one of the same kind lies beside it
			continue;
		}
		if (!IsBottle(icon) && spot < (int)std::size(kSpots))
		{
			addIcon(icon, kSpots[spot++]);
		}
	}
	addIcon(main, kMainSpot);

	pieces.push_back(FromSheet(plate + CELL_FRONT, cx, cy, size));
	return pieces;
}

static void LoadPicture(const std::string& recipe, const std::string& file)
{
	const std::wstring wide(file.begin(), file.end());		// our own file names are plain ASCII
	const int texture = Texture_Load(wide.c_str(), true);
	if (texture != TEXTURE_INVALID_ID)
	{
		g_Pictures[recipe] = texture;
	}
}

void DishPicture_Initialize()
{
	g_TexDishes = Texture_Load("ui/dishes", L"assets/textures/dishes.png");
	g_Service.Start(LoadApiKey("api_key.txt"));
}

void DishPicture_Finalize()
{
	g_Service.Stop();
	g_Painting.clear();
	for (auto& p : g_Pictures)
	{
		Texture_Release(p.second);
	}
	g_Pictures.clear();
	Texture_Release(g_TexDishes);
}

void DishPicture_Update()
{
	ImageResult r;
	while (g_Service.Poll(r))
	{
		g_Painting.erase(r.key);
		if (!r.file.empty())
		{
			LoadPicture(r.key, r.file);
		}
		// Failed: nothing to do, our own picture simply stays
	}
}

void DishPicture_Request(const FoodData& dish, const std::vector<Ingredient>& items)
{
	if (dish.bad || FindPicture(dish) != TEXTURE_INVALID_ID || g_Painting.count(dish.recipe) > 0)
	{
		return;
	}

	// Painted before, maybe days ago: take the file. This works without internet too.
	const std::string file = DishPictureFile(dish.recipe);
	if (std::filesystem::exists(file))
	{
		LoadPicture(dish.recipe, file);
		return;
	}
	if (dish.source == FoodSource::Fallback)
	{
		return;		// the AI couldn't be reached a moment ago
	}

	g_Painting.insert(dish.recipe);
	g_Service.Request(dish.recipe, DishPicturePrompt(dish, items));
}

bool DishPicture_IsPainting(const FoodData& dish)
{
	return !dish.bad && g_Painting.count(dish.recipe) > 0;
}

bool DishPicture_HasPicture(const FoodData& dish)
{
	return FindPicture(dish) != TEXTURE_INVALID_ID;
}

void DishPicture_DrawSprite(const FoodData& dish, float cx, float cy, float size)
{
	for (const Piece& p : BuildPieces(dish, cx, cy, size))
	{
		const float width = (float)Texture_GetWidth(p.texture), height = (float)Texture_GetHeight(p.texture);
		SpriteDrawParams params;
		params.color = p.color;
		Sprite_Draw(p.texture, p.x - p.size * 0.5f, p.y - p.size * 0.5f, p.size, p.size,
			p.u * width, p.v * height, (int)(p.w * width), (int)(p.h * height), params);
	}
}

void DishPicture_DrawCanvas(const FoodData& dish, float cx, float cy, float size)
{
	for (const Piece& p : BuildPieces(dish, cx, cy, size))
	{
		Canvas_Image(p.texture, p.x, p.y, p.size, p.size, p.u, p.v, p.w, p.h,
			{ (unsigned char)(p.color.x * 255), (unsigned char)(p.color.y * 255), (unsigned char)(p.color.z * 255) });
	}
}

// In flight it is small and fast: the finished picture, or only the main
void DishPicture_DrawBillboard(const FoodData& dish, const XMFLOAT3& position, float size)
{
	BillboardDrawParams params;
	params.size = { size, size };

	const int picture = FindPicture(dish);
	if (dish.bad)
	{
		const Piece p = FromSheet(CELL_BAD + dish.badLook, 0.0f, 0.0f, size);
		params.uv_rect = { p.u, p.v, p.w, p.h };
		Billboard_Draw(g_TexDishes, position, params);
	}
	else if (picture != TEXTURE_INVALID_ID)
	{
		Billboard_Draw(picture, position, params);
	}
	else
	{
		IngredientIcon_DrawBillboard(FindMain(dish), position, size * 0.75f);
	}
}
