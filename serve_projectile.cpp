/*============================================================================
Contents   :  [serve_projectile.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <iterator>

#include "billboard.h"
#include "texture.h"
#include "camera.h"
#include "camera_manager.h"
#include "serve_projectile.h"
#include "game_player.h"
#include "game_enemy.h"
#include "enemy_manager.h"
#include "game_explosion.h"
#include "game_event.h"
#include "BattleRules.h"

using namespace DirectX;

static constexpr int   MAX_DISHES = 8;
static constexpr int   MAX_SPLASHES = 8;
static constexpr int   TRAIL = 14;
static constexpr float TRAIL_STEP = 0.025f;
static constexpr float START_HEIGHT = 1.2f;
static constexpr float SPREAD = 1.5f;
static constexpr float FLAVOR_DELAY = 0.9f;
static constexpr float MIN_TIME = 0.45f;
static constexpr float FULL_DISTANCE = 12.0f;
static constexpr float FLOOR_GAP = 0.35f;
static constexpr float SKIP_HIT_HEIGHT = 1.0f;
static constexpr float DASH_AHEAD = 0.6f;
static constexpr float SPLASH_TIME = 0.35f;
static constexpr float DISH_SIZE = 0.9f;

enum FlightShape
{
	kShape_Arch,
	kShape_Skip,
	kShape_ZigZag,
	kShape_Dash,
};

struct FlightStyle
{
	FlightShape shape;
	float speed;
	float height;
	int   count;
	float side;
	float hold;
	float shake;
	int   trail;
};

static const FlightStyle kFlight[TASTE_COUNT + 1] =
{
	//shape          speed  height count side  hold   shake  trail
	{ kShape_Arch,   11.0f, 6.0f,  0,    0.0f, 0.0f,  0.0f,  10 },	// sweet: a big soft lob, drops on from above
	{ kShape_Skip,   14.0f, 1.8f,  0,    0.0f, 0.0f,  0.0f,  14 },	// salty: a skipping stone
	{ kShape_ZigZag, 20.0f, 1.0f,  4,    1.6f, 0.0f,  0.0f,  12 },	// sour : a zig-zag
	{ kShape_Dash,   40.0f, 0.0f,  0,    0.0f, 0.25f, 0.1f,  14 },	// spicy: charge, then dash, boiling all the way
	{ kShape_Arch,   16.0f, 2.5f,  0,    0.0f, 0.0f,  0.0f,   8 },	// no taste: the plain arc
};

// Like a real one: each skip shorter and lower than the last
static const float kSkipTouch[] = { 0.25f, 0.58f, 0.82f };
static const float kSkipHop[] = { 0.25f, 1.0f, 0.6f, 0.3f };

static const XMFLOAT4 kTasteColor[TASTE_COUNT] =
{
	{ 1.00f, 0.55f, 0.75f, 1.0f },		// sweet: pink
	{ 0.55f, 0.75f, 1.00f, 1.0f },		// salty: blue
	{ 1.00f, 0.90f, 0.30f, 1.0f },		// sour: yellow
	{ 1.00f, 0.35f, 0.20f, 1.0f },		// spicy: red
};

struct Dish
{
	bool     active = false;
	int      style = TASTE_COUNT;
	float    delay = 0.0f;
	float    time = 0.0f;
	float    duration = 1.0f;
	float    scale = 1.0f;
	float    push = 0.0f;
	int      touches = 0;
	XMFLOAT3 start{};
	XMFLOAT3 position{};
	XMFLOAT4 color{};
	XMFLOAT3 trail[TRAIL]{};
	int      trailCount = 0;
	float    trailTimer = 0.0f;
};

struct Splash
{
	bool     active = false;
	float    age = 0.0f;
	XMFLOAT3 position{};
	XMFLOAT4 color{};
};

static Dish   g_Dishes[MAX_DISHES];
static Splash g_Splashes[MAX_SPLASHES];
static int    g_TexPlate = -1, g_TexFood = -1, g_TexGlow = -1;

static int    g_ServeFlavors[TASTE_COUNT + 1];
static int    g_ServeFlavorCount = 0;
static int    g_SameFlavor[TASTE_COUNT + 1];

static bool GetTarget(XMFLOAT3* target, float* ground)
{
	const GameEnemy* boss = EnemyManager_FindFirst(kEnemyType_Boss);
	if (!boss)
	{
		return false;
	}
	*target = boss->GetAABB().GetCenter();
	*ground = boss->GetPosition().y;
	return true;
}

static bool HitsBoss(const XMFLOAT3& position)
{
	const GameEnemy* boss = EnemyManager_FindFirst(kEnemyType_Boss);
	return boss && CollisionAABB(0.3f, 0.3f, 0.3f, position).IsOverlap(boss->GetAABB());
}

static void Land(Dish& d)
{
	GameExplosion_Spawn(d.position);
	GameEvent_Post(kGameEvent_ServeLanded);
	d.active = false;
}

static void SpawnSplash(const XMFLOAT3& position, const XMFLOAT4& color)
{
	for (Splash& s : g_Splashes)
	{
		if (!s.active)
		{
			s = Splash{ true, 0.0f, position, color };
			return;
		}
	}
}

// 0 at whole numbers, +-1 halfway: straight lines with sharp corners
static float Triangle(float x)
{
	return asinf(sinf(x * XM_PI)) * (2.0f / XM_PI);
}

// A restless jitter between -1 and 1: two waves that never line up
static float Boil(float time, float offset)
{
	return 0.6f * sinf(time * 71.0f + offset) + 0.4f * sinf(time * 113.0f + offset * 2.3f);
}

// A hop from height a to height b, `top` above the straight line between them. u: 0 -> 1.
static float Hop(float a, float b, float top, float u)
{
	return a + (b - a) * u + 4.0f * top * u * (1.0f - u);
}

static float SkipHeight(const Dish& d, const FlightStyle& style, float t, float startY, float ground, float endY)
{
	const int touches = (int)std::size(kSkipTouch);
	int hop = 0;
	while (hop < touches && t >= kSkipTouch[hop])
	{
		hop++;
	}
	const float from = (hop == 0) ? 0.0f : kSkipTouch[hop - 1];
	const float to = (hop == touches) ? 1.0f : kSkipTouch[hop];
	const float floor = ground + FLOOR_GAP;
	const float a = (hop == 0) ? startY : floor;
	const float b = (hop == touches) ? endY : floor;
	return Hop(a, b, kSkipHop[hop] * style.height * d.scale, (t - from) / (to - from));
}

void ServeProjectile_Initialize()
{
	g_TexPlate = Texture_Load("fx/serve_plate", L"assets/textures/serve_plate.png");
	g_TexFood = Texture_Load("fx/serve_food", L"assets/textures/serve_food.png");
	g_TexGlow = Texture_Load("fx/serve_glow", L"assets/textures/serve_glow.png");
	ServeProjectile_Finalize();
}

void ServeProjectile_Finalize()
{
	for (Dish& d : g_Dishes)
	{
		d.active = false;
	}
	for (Splash& s : g_Splashes)
	{
		s.active = false;
	}
}

void ServeProjectile_Throw(const FoodData& food, int index)
{
	Dish* d = nullptr;
	for (Dish& slot : g_Dishes)
	{
		if (!slot.active)
		{
			d = &slot;
			break;
		}
	}
	if (!d)
	{
		GameEvent_Post(kGameEvent_ServeLanded);
		return;
	}

	const XMFLOAT3& player = GamePlayer_GetPosition();
	XMFLOAT3 target;
	float ground = 0.0f;
	if (!GetTarget(&target, &ground))
	{
		target = { player.x, player.y + START_HEIGHT, player.z + 5.0f };
	}

	const int taste = StrongestTaste(food);
	const int style = (taste >= 0) ? taste : TASTE_COUNT;

	if (index == 0)
	{
		g_ServeFlavorCount = 0;
		std::fill(std::begin(g_SameFlavor), std::end(g_SameFlavor), 0);
	}
	int group = 0;
	while (group < g_ServeFlavorCount && g_ServeFlavors[group] != style)
	{
		group++;
	}
	if (group == g_ServeFlavorCount)
	{
		g_ServeFlavors[g_ServeFlavorCount++] = style;
	}
	const int rank = g_SameFlavor[style]++;

	const float distance = sqrtf((target.x - player.x) * (target.x - player.x) + (target.z - player.z) * (target.z - player.z));

	*d = Dish{};
	d->active = true;
	d->style = style;
	d->delay = group * FLAVOR_DELAY;
	d->duration = std::max(distance / kFlight[style].speed, MIN_TIME);
	d->scale = std::clamp(distance / FULL_DISTANCE, 0.4f, 1.0f);
	d->push = (index == 0) ? 0.0f : ((index % 2 == 1) ? SPREAD : -SPREAD);
	d->start = { player.x, player.y + START_HEIGHT, player.z };
	d->position = d->start;
	d->color = (taste >= 0) ? kTasteColor[taste] : XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f };
}

void ServeProjectile_Update(float delta_time)
{
	for (Splash& s : g_Splashes)
	{
		if (s.active)
		{
			s.age += delta_time;
			s.active = s.age < SPLASH_TIME;
		}
	}

	for (Dish& d : g_Dishes)
	{
		if (!d.active)
		{
			continue;
		}
		if (d.delay > 0.0f)
		{
			d.delay -= delta_time;
			continue;
		}

		XMFLOAT3 target;
		float ground;
		if (!GetTarget(&target, &ground))
		{
			Land(d);
			continue;
		}

		const FlightStyle& style = kFlight[d.style];
		d.time += delta_time;

		// Progress along the path
		float t = d.time / d.duration;
		if (style.shape == kShape_Dash)
		{
			const float u = std::max(d.time - style.hold, 0.0f) / d.duration;
			t = u * u;
		}
		t = std::min(t, 1.0f);

		const XMVECTOR from = XMLoadFloat3(&d.start);
		const XMVECTOR to = XMLoadFloat3(&target);
		XMVECTOR flat = XMVectorSetY(to - from, 0.0f);
		flat = (XMVectorGetX(XMVector3LengthSq(flat)) > 0.0001f) ? XMVector3Normalize(flat) : XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
		const XMVECTOR side = XMVector3Cross(XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), flat);
		const XMVECTOR begin = (style.shape == kShape_Dash) ? from + flat * DASH_AHEAD : from;
		XMVECTOR pos = XMVectorLerp(begin, to, t) + side * (d.push * 4.0f * t * (1.0f - t));

		switch (style.shape)
		{
		case kShape_Arch:
			pos += XMVectorSet(0.0f, 4.0f * style.height * d.scale * t * (1.0f - t), 0.0f, 0.0f);
			break;

		case kShape_Skip:
			// The last hop goes into the boss's legs
			pos = XMVectorSetY(pos, SkipHeight(d, style, t, d.start.y, ground, std::min(target.y, ground + SKIP_HIT_HEIGHT)));
			if (d.touches < (int)std::size(kSkipTouch) && t >= kSkipTouch[d.touches])
			{
				d.touches++;
				XMFLOAT3 at;
				XMStoreFloat3(&at, XMVectorSetY(pos, ground + 0.05f));
				SpawnSplash(at, d.color);
			}
			break;

		case kShape_ZigZag:
		{
			const float settle = std::min((1.0f - t) * 4.0f, 1.0f);
			pos += side * (style.side * d.scale * settle * Triangle(t * style.count));
			pos += XMVectorSet(0.0f, 4.0f * style.height * d.scale * t * (1.0f - t), 0.0f, 0.0f);
			break;
		}

		case kShape_Dash:
			break;
		}

		// Boiling shake, stronger while it holds
		if (style.shake > 0.0f)
		{
			const float charge = (d.time < style.hold) ? 1.0f + d.time / style.hold : 1.0f;
			const float amount = style.shake * charge;
			pos += side * (amount * Boil(d.time, 0.0f)) + XMVectorSet(0.0f, amount * Boil(d.time, 1.7f), 0.0f, 0.0f);
		}
		XMStoreFloat3(&d.position, pos);

		// The trail
		d.trailTimer -= delta_time;
		if (d.trailTimer <= 0.0f)
		{
			d.trailTimer += TRAIL_STEP;
			for (int i = TRAIL - 1; i > 0; i--)
			{
				d.trail[i] = d.trail[i - 1];
			}
			d.trail[0] = d.position;
			d.trailCount = std::min(d.trailCount + 1, style.trail);
		}

		if (t >= 1.0f || HitsBoss(d.position))
		{
			Land(d);
		}
	}
}

void ServeProjectile_Draw()
{
	const Camera* camera = CameraManager_GetActive();
	const XMFLOAT3 front = camera ? camera->GetFront() : XMFLOAT3{ 0.0f, 0.0f, 1.0f };

	// Splashes
	for (const Splash& s : g_Splashes)
	{
		if (!s.active)
		{
			continue;
		}
		const float k = s.age / SPLASH_TIME;
		BillboardDrawParams ring;
		ring.size = { DISH_SIZE * (0.6f + 1.6f * k), DISH_SIZE * (0.3f + 0.5f * k) };
		ring.color = { s.color.x, s.color.y, s.color.z, 0.9f * (1.0f - k) };
		Billboard_Draw(g_TexGlow, s.position, ring);

		for (int i = 0; i < 3; i++)
		{
			const float angle = i * (XM_2PI / 3.0f);
			const float out = 2.0f * s.age;
			const XMFLOAT3 drop = {
				s.position.x + cosf(angle) * out,
				s.position.y + 4.0f * s.age - 12.0f * s.age * s.age,
				s.position.z + sinf(angle) * out };
			BillboardDrawParams p;
			p.size = { DISH_SIZE * 0.25f, DISH_SIZE * 0.25f };
			p.color = { s.color.x, s.color.y, s.color.z, 1.0f - k };
			Billboard_Draw(g_TexGlow, drop, p);
		}
	}

	for (const Dish& d : g_Dishes)
	{
		if (!d.active || d.delay > 0.0f)
		{
			continue;
		}

		// The trail
		for (int i = 1; i < d.trailCount; i++)
		{
			const float k = 1.0f - (float)i / d.trailCount;
			BillboardDrawParams glow;
			glow.size = { DISH_SIZE * (0.4f + 0.9f * k), DISH_SIZE * (0.4f + 0.9f * k) };
			glow.color = { d.color.x, d.color.y, d.color.z, 0.9f * k };
			Billboard_Draw(g_TexGlow, d.trail[i], glow);
		}

		// A halo just behind the plate, so the dish stands out against the floor.
		BillboardDrawParams halo;
		halo.size = { DISH_SIZE * 1.6f, DISH_SIZE * 1.6f };
		halo.color = { d.color.x, d.color.y, d.color.z, 0.7f };
		const XMFLOAT3 behind = { d.position.x + front.x * 0.05f, d.position.y, d.position.z + front.z * 0.05f };
		Billboard_Draw(g_TexGlow, behind, halo);

		// The plate and the food 
		BillboardDrawParams plate;
		plate.size = { DISH_SIZE, DISH_SIZE };
		Billboard_Draw(g_TexPlate, d.position, plate);

		BillboardDrawParams food;
		food.size = { DISH_SIZE * 0.65f, DISH_SIZE * 0.55f };
		food.color = d.color;
		const XMFLOAT3 onTop = { d.position.x - front.x * 0.05f, d.position.y + 0.08f, d.position.z - front.z * 0.05f };
		Billboard_Draw(g_TexFood, onTop, food);
	}
}

bool ServeProjectile_IsFlying()
{
	for (const Dish& d : g_Dishes)
	{
		if (d.active)
		{
			return true;
		}
	}
	return false;
}