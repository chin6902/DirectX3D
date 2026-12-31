/*============================================================================
Contents   :  [ingredient_drop.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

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
#include "info_card.h"
#include "Ingredient.h"
#include "game_audio.h"

using namespace DirectX;

static constexpr int   MAX_ITEMS = 16;
static constexpr int   FIELD_COUNT = 7;			// this many lie on the stage
static constexpr int   FIELD_EXTRA = 2;			// more, when a needed taste is nowhere on it
static constexpr float SPAWN_EVERY = 2.0f;
static constexpr float FIRST_EVERY = 0.4f;		// quicker until the stage is filled once
static constexpr float FALL_TIME = 1.2f;
static constexpr float FALL_HEIGHT = 9.0f;
static constexpr float LIFE = 50.0f;
static constexpr float LIFE_SPREAD = 10.0f;		// 40 to 60 seconds, so they don't all disappear together
static constexpr float BLINK_TIME = 6.0f;		// blinks before it disappears
static constexpr float TOSS_LIFE = 3.0f;
static constexpr float TOSS_DISTANCE = 1.5f;
static constexpr float TOSS_LOCK = 0.5f;		// can't be taken again for this long
static constexpr float PICK_RADIUS = 0.8f;
static constexpr float NEAR_PLAYER = 6.0f;		// falls 6 to 20 units from the player
static constexpr float FAR_PLAYER = 20.0f;
static constexpr float BOSS_SPACE = 6.0f;
static constexpr float EDGE_SPACE = 2.0f;
static constexpr float SPACE_BETWEEN = 6.0f;
static constexpr float FLOAT_HEIGHT = 0.9f;
static constexpr float ICON_SIZE = 1.1f;
static constexpr float LABEL_GAP = 6.0f;			// pixels between two labels
static constexpr float LABEL_EASE = 0.25f;		// how fast a label slides to its new place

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
	bool  labelled = false;		// had a label in the last frame
	float labelX = 0.0f;		// where the label is now, seen from its normal place
	float labelY = 0.0f;
	float placeX = 0.0f;		// where it slides to
	float placeY = 0.0f;
};

static FieldItem    g_Items[MAX_ITEMS];
static DropDirector g_Director;
static std::mt19937 g_Random{ std::random_device{}() };
static float g_SpawnTimer = 0.0f;
static bool  g_FirstFill = true;
static float g_Time = 0.0f;
static int   g_TexRing = -1;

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

// How much of each needed taste is still missing on the stage
static Taste MissingOnStage()
{
	Taste missing = Battle_GetOrder().need;
	for (const FieldItem& f : g_Items)
	{
		for (int k = 0; k < TASTE_COUNT; k++)
		{
			if (f.active)
			{
				missing.value[k] = std::max(missing.value[k] - f.item.taste.value[k], 0);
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
			f->life = LIFE + Random(-LIFE_SPREAD, LIFE_SPREAD);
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

	GameAudio_PlayPitched(SND_PICKUP, 0.9f + 0.08f * Basket_GetCount());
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

// ============================================================
// Labels (Inspect). They must not cover each other.
// ============================================================
struct Rect
{
	float x, y, w, h;
};

static bool IsOverlap(const Rect& a, const Rect& b)
{
	return a.x < b.x + b.w + LABEL_GAP && b.x < a.x + a.w + LABEL_GAP &&
		a.y < b.y + b.h + LABEL_GAP && b.y < a.y + a.h + LABEL_GAP;
}

// The parts of the screen that belong to the UI: ticket and note, basket cards, dish cards
static const Rect kReserved[] =
{
	{ SCREEN_WIDTH - 500.0f, 0.0f, 500.0f, 260.0f },
	{ 0.0f, SCREEN_HEIGHT - 330.0f, 640.0f, 330.0f },
	{ SCREEN_WIDTH - 440.0f, SCREEN_HEIGHT - 440.0f, 440.0f, 440.0f },
};

static bool IsPlaceFree(const Rect& r, const std::vector<Rect>& placed)
{
	if (r.x < 0.0f || r.y < 0.0f || r.x + r.w > SCREEN_WIDTH || r.y + r.h > SCREEN_HEIGHT)
	{
		return false;
	}
	for (const Rect& u : kReserved)
	{
		if (IsOverlap(r, u)) return false;
	}
	for (const Rect& p : placed)
	{
		if (IsOverlap(r, p)) return false;
	}
	return true;
}

// The normal place, else the one from the last frame (so labels don't jump around),
// else rings of places around it, each further away
static bool FindPlace(const Rect& normal, const std::vector<Rect>& placed, float* dx, float* dy)
{
	if (IsPlaceFree(normal, placed))
	{
		*dx = *dy = 0.0f;
		return true;
	}
	if (IsPlaceFree({ normal.x + *dx, normal.y + *dy, normal.w, normal.h }, placed))
	{
		return true;
	}
	for (int ring = 1; ring <= 8; ring++)
	{
		const float distance = ring * 40.0f;
		for (int i = 0; i < 16; i++)
		{
			const float angle = -XM_PIDIV2 + i * XM_2PI / 16.0f;		// up first
			const float x = cosf(angle) * distance, y = sinf(angle) * distance;
			if (IsPlaceFree({ normal.x + x, normal.y + y, normal.w, normal.h }, placed))
			{
				*dx = x;
				*dy = y;
				return true;
			}
		}
	}
	return false;
}

void IngredientDrop_DrawLabels()
{
	if (PlayerMode_Get() != kInput_Inspect)
	{
		for (FieldItem& f : g_Items)
		{
			f.labelled = false;
		}
		return;
	}

	struct Label
	{
		FieldItem* item;
		float x, y;			// the ingredient on the screen
	};
	std::vector<Label> labels;
	for (FieldItem& f : g_Items)
	{
		float x, y;
		if (f.active && CameraManager_WorldToScreen({ f.x, Height(f), f.z }, &x, &y) &&
			x > 0.0f && x < SCREEN_WIDTH && y > 0.0f && y < SCREEN_HEIGHT)
		{
			labels.push_back({ &f, x, y });
		}
	}

	// The nearest one (lowest on the screen) chooses its place first
	std::sort(labels.begin(), labels.end(), [](const Label& a, const Label& b) { return a.y > b.y; });

	std::vector<Rect> placed;
	for (const Label& l : labels)
	{
		FieldItem& f = *l.item;
		const Rect normal = { l.x - INGREDIENT_CARD_W * 0.5f, l.y - INGREDIENT_CARD_H - 55.0f, INGREDIENT_CARD_W, INGREDIENT_CARD_H };
		if (!FindPlace(normal, placed, &f.placeX, &f.placeY))
		{
			f.labelled = false;
			continue;		// no room at all: turn the camera a little
		}
		placed.push_back({ normal.x + f.placeX, normal.y + f.placeY, normal.w, normal.h });

		// Slide there, but appear at the right place
		f.labelX += (f.placeX - f.labelX) * (f.labelled ? LABEL_EASE : 1.0f);
		f.labelY += (f.placeY - f.labelY) * (f.labelled ? LABEL_EASE : 1.0f);
		f.labelled = true;

		const float x = normal.x + f.labelX, y = normal.y + f.labelY;
		const XMFLOAT3 c = IngredientIcon_RarityColor(f.item.rarity);
		Canvas_Begin(0.0f, 0.0f);
		Canvas_Line(l.x, l.y, x + normal.w * 0.5f, y + normal.h * 0.5f,
			{ (unsigned char)(c.x * 255), (unsigned char)(c.y * 255), (unsigned char)(c.z * 255), 200 }, 3.0f);		// which label belongs to which
		InfoCard_DrawIngredient(f.item, x, y);
	}
}
