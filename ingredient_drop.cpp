/*============================================================================
Contents   :  [ingredient_drop.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <random>

#include "ingredient_drop.h"
#include "ingredient_icon.h"
#include "config.h"
#include "collider.h"
#include "circle_shadow.h"
#include "render_state.h"
#include "texture.h"
#include "camera.h"
#include "camera_manager.h"
#include "cooking_canvas.h"
#include "game_player.h"
#include "player_mode.h"
#include "game_battle.h"
#include "basket.h"
#include "Ingredient.h"

using namespace DirectX;

static constexpr int   MAX_ITEMS = 16;
static constexpr int   FIELD_COUNT = 7;			// this many lie on the stage
static constexpr int   FIELD_EXTRA = 2;			// more, when a needed taste is nowhere on it
static constexpr float SPAWN_EVERY = 2.0f;
static constexpr float FIRST_EVERY = 0.4f;		// quicker until the stage is filled once
static constexpr float FALL_TIME = 1.2f;
static constexpr float FALL_HEIGHT = 9.0f;
static constexpr float LIFE = 30.0f;
static constexpr float BLINK_TIME = 5.0f;		// blinks before it disappears
static constexpr float TOSS_LIFE = 3.0f;
static constexpr float TOSS_DISTANCE = 1.5f;
static constexpr float TOSS_LOCK = 0.5f;		// can't be taken again for this long
static constexpr float PICK_RADIUS = 0.8f;
static constexpr float NEAR_PLAYER = 6.0f;		// falls 6 to 16 units from the player
static constexpr float FAR_PLAYER = 16.0f;
static constexpr float BOSS_SPACE = 6.0f;
static constexpr float EDGE_SPACE = 2.0f;
static constexpr float SPACE_BETWEEN = 3.0f;
static constexpr float FLOAT_HEIGHT = 0.9f;
static constexpr float ICON_SIZE = 1.1f;
static constexpr float LABEL_W = 164.0f;
static constexpr float LABEL_H = 122.0f;

struct FieldItem
{
	bool       active = false;
	Ingredient item;
	float x = 0.0f;
	float z = 0.0f;
	float fall = 0.0f;			// 0 .. FALL_TIME, then it lies on the ground
	float age = 0.0f;			// seconds on the ground
	float life = LIFE;
	bool  locked = false;		// just tossed: can't be taken again at once
};

static FieldItem    g_Items[MAX_ITEMS];
static DropDirector g_Director;
static std::mt19937 g_Random{ std::random_device{}() };
static float g_SpawnTimer = 0.0f;
static bool  g_FirstFill = true;
static float g_Time = 0.0f;
static int   g_TexRing = -1;

static const CanvasColor kTasteColor[TASTE_COUNT] =
{
	{ 235, 120, 170 },		// sweet: pink
	{ 120, 160, 210 },		// salty: blue
	{ 220, 195, 50 },		// sour: yellow
	{ 220, 75, 55 },		// spicy: red
};

static float Random(float low, float high)
{
	return std::uniform_real_distribution<float>(low, high)(g_Random);
}

static FieldItem* FreeItem()
{
	for (FieldItem& f : g_Items)
	{
		if (!f.active)
		{
			return &f;
		}
	}
	return nullptr;
}

static bool IsFree(float x, float z)
{
	const float r = sqrtf(x * x + z * z);
	if (r < BOSS_SPACE || r > STAGE_RADIUS - EDGE_SPACE)
	{
		return false;
	}
	for (const FieldItem& f : g_Items)
	{
		if (f.active && (f.x - x) * (f.x - x) + (f.z - z) * (f.z - z) < SPACE_BETWEEN * SPACE_BETWEEN)
		{
			return false;
		}
	}
	return true;
}

// The tastes the order needs that nothing on the stage has
static Taste MissingOnStage()
{
	Taste missing = Battle_GetOrder().need;
	for (const FieldItem& f : g_Items)
	{
		for (int k = 0; k < TASTE_COUNT; k++)
		{
			if (f.active && f.item.taste.value[k] >= 2)
			{
				missing.value[k] = 0;
			}
		}
	}
	return missing;
}

static void Spawn(const Taste& missing)
{
	FieldItem* f = FreeItem();
	if (!f)
	{
		return;
	}
	const XMFLOAT3& player = GamePlayer_GetPosition();
	for (int i = 0; i < 40; i++)
	{
		const float angle = Random(0.0f, XM_2PI);
		const float distance = Random(NEAR_PLAYER, FAR_PLAYER);
		const float x = player.x + cosf(angle) * distance;
		const float z = player.z + sinf(angle) * distance;
		if (IsFree(x, z))
		{
			*f = FieldItem{};
			f->active = true;
			f->x = x;
			f->z = z;
			if (TasteTotal(missing) > 0)
			{
				g_Director.sinceHelp = 99;		// don't wait for the "1 in 3": this one helps
			}
			f->item = GetIngredient(PickDrop(g_Director, TasteTotal(missing) > 0 ? missing : Battle_GetOrder().need, g_Random));
			return;
		}
	}
	// No free spot this time: the next try comes with the next timer
}

static bool IsLanded(const FieldItem& f)
{
	return f.fall >= FALL_TIME;
}

static float Height(const FieldItem& f)
{
	const float t = std::min(f.fall / FALL_TIME, 1.0f);
	const float bob = IsLanded(f) ? 0.12f * sinf(g_Time * 3.0f + f.x) : 0.0f;
	return FLOAT_HEIGHT + FALL_HEIGHT * (1.0f - t * t) + bob;
}

static bool IsBlinkedOff(const FieldItem& f)
{
	return f.life - f.age < BLINK_TIME && sinf(g_Time * 20.0f) < 0.0f;
}

static void UpdateItem(FieldItem& f, float delta_time)
{
	if (!IsLanded(f))
	{
		f.fall += delta_time;
		return;
	}

	f.age += delta_time;
	if (f.age >= f.life)
	{
		f.active = false;
		return;
	}

	const bool touching = Collider_Overlap(GamePlayer_GetCollider(), Collider_Cylinder({ f.x, 0.0f, f.z }, PICK_RADIUS, 2.0f));
	if (!touching)
	{
		if (f.age > TOSS_LOCK)
		{
			f.locked = false;
		}
		return;
	}
	if (f.locked)
	{
		return;
	}

	// Free this place first: the item pushed out of a full basket may need it
	const Ingredient taken = f.item;
	f.active = false;

	Ingredient pushed;
	if (Basket_Add(taken, &pushed))
	{
		IngredientDrop_Toss(pushed);
	}
}

void IngredientDrop_Initialize()
{
	for (FieldItem& f : g_Items)
	{
		f = FieldItem{};
	}
	g_Director = DropDirector{};
	g_SpawnTimer = 0.0f;
	g_FirstFill = true;
	g_Time = 0.0f;
	g_TexRing = Texture_Load("fx/cook_ring", L"assets/textures/cook_ring.png");
}

void IngredientDrop_Finalize()
{
	for (FieldItem& f : g_Items)
	{
		f.active = false;
	}
	Texture_Release(g_TexRing);
}

void IngredientDrop_Update(float delta_time)
{
	g_Time += delta_time;

	g_SpawnTimer -= delta_time;
	const int count = IngredientDrop_GetCount();
	const Taste missing = MissingOnStage();
	if (count >= FIELD_COUNT)
	{
		g_FirstFill = false;
	}
	if (g_SpawnTimer <= 0.0f && count < FIELD_COUNT + (TasteTotal(missing) > 0 ? FIELD_EXTRA : 0))
	{
		Spawn(missing);
		g_SpawnTimer = g_FirstFill ? FIRST_EVERY : SPAWN_EVERY;
	}

	for (FieldItem& f : g_Items)
	{
		if (f.active)
		{
			UpdateItem(f, delta_time);
		}
	}
}

void IngredientDrop_Toss(const Ingredient& item)
{
	FieldItem* f = FreeItem();
	if (!f)
	{
		return;
	}
	const XMFLOAT3& player = GamePlayer_GetPosition();
	const XMFLOAT3& front = GamePlayer_GetFrontVector();

	*f = FieldItem{};
	f->active = true;
	f->item = item;
	f->x = player.x - front.x * TOSS_DISTANCE;
	f->z = player.z - front.z * TOSS_DISTANCE;
	f->fall = FALL_TIME;		// already on the ground
	f->life = TOSS_LIFE;
	f->locked = true;
}

int IngredientDrop_GetCount()
{
	int count = 0;
	for (const FieldItem& f : g_Items)
	{
		count += f.active ? 1 : 0;
	}
	return count;
}

void IngredientDrop_DrawDecals()
{
	for (const FieldItem& f : g_Items)
	{
		if (!f.active || IsBlinkedOff(f))
		{
			continue;
		}
		// While it falls the ring closes in on the spot
		const float t = std::min(f.fall / FALL_TIME, 1.0f);
		const float size = 1.8f + 2.2f * (1.0f - t);
		const XMFLOAT3 c = IngredientIcon_RarityColor(f.item.rarity);
		CircleShadow_DrawDecal(g_TexRing, { f.x, 0.0f, f.z }, { size, size }, { c.x, c.y, c.z, 0.4f + 0.4f * t });
	}
	RenderState_Set3D();
}

void IngredientDrop_DrawBillboards()
{
	const Camera* camera = CameraManager_GetActive();
	const XMFLOAT3 front = camera ? camera->GetFront() : XMFLOAT3{ 0.0f, 0.0f, 1.0f };

	for (const FieldItem& f : g_Items)
	{
		if (!f.active || IsBlinkedOff(f))
		{
			continue;
		}
		const float y = Height(f);
		const XMFLOAT3 c = IngredientIcon_RarityColor(f.item.rarity);
		const int plate = (f.item.role == kRole_Main) ? kIconPlateMain : kIconPlateSeasoning;

		// The plate a little behind the picture, so the picture is drawn on top
		IngredientIcon_DrawBillboard(plate, { f.x + front.x * 0.05f, y, f.z + front.z * 0.05f }, ICON_SIZE * 1.35f, { c.x, c.y, c.z, 1.0f });
		IngredientIcon_DrawBillboard(f.item.icon, { f.x, y, f.z }, ICON_SIZE);
	}
}

// x, y: the top left corner
static void DrawLabel(const Ingredient& item, float x, float y)
{
	const XMFLOAT3 c = IngredientIcon_RarityColor(item.rarity);
	Canvas_Begin(x, y);
	Canvas_Panel(LABEL_W, LABEL_H, { 20, 24, 30, 225 }, { (unsigned char)(c.x * 255), (unsigned char)(c.y * 255), (unsigned char)(c.z * 255) });
	Canvas_Text(10.0f, 6.0f, item.name.c_str(), { 250, 245, 235 }, 19.0f);
	Canvas_Text(10.0f, 27.0f, item.role == kRole_Main ? "Main ingredient" : "Seasoning",
		item.role == kRole_Main ? CanvasColor{ 242, 196, 109 } : CanvasColor{ 200, 190, 175 }, 14.0f);

	for (int k = 0; k < TASTE_COUNT; k++)
	{
		const float row = 48.0f + k * 17.0f;
		char value[8];
		snprintf(value, sizeof(value), "%d", item.taste.value[k]);
		Canvas_Text(10.0f, row - 2.0f, TasteName(k), { 200, 190, 175 }, 14.0f);
		Canvas_Bar(54.0f, row + 3.0f, 80.0f, 8.0f, item.taste.value[k] / 5.0f, kTasteColor[k]);
		Canvas_Text(142.0f, row - 2.0f, value, { 250, 245, 235 }, 14.0f);
	}
	Canvas_Begin(0.0f, 0.0f);
}

void IngredientDrop_DrawLabels()
{
	if (PlayerMode_Get() != kInput_Inspect)
	{
		return;
	}
	for (const FieldItem& f : g_Items)
	{
		float x, y;
		if (!f.active || !CameraManager_WorldToScreen({ f.x, Height(f) + 0.9f, f.z }, &x, &y))
		{
			continue;
		}
		x -= LABEL_W * 0.5f;
		y -= LABEL_H;

		// It would be hidden by the top of the screen or by the order ticket: put it under the ingredient
		const bool onTicket = x + LABEL_W > SCREEN_WIDTH - 500.0f && y < 190.0f;
		if (y < 0.0f || onTicket)
		{
			CameraManager_WorldToScreen({ f.x, Height(f) - 0.9f, f.z }, &x, &y);
			x -= LABEL_W * 0.5f;
		}
		DrawLabel(f.item, x, y);
	}
}
