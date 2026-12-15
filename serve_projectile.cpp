/*============================================================================
Contents   :  [serve_projectile.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#include "billboard.h"
#include "texture.h"
#include "camera.h"
#include "camera_manager.h"
#include "serve_projectile.h"

#include <algorithm>
#include <cmath>

#include "game_player.h"
#include "game_enemy.h"
#include "enemy_manager.h"
#include "game_explosion.h"
#include "game_event.h"
#include "BattleRules.h"

using namespace DirectX;

static constexpr int   MAX_DISHES = 8;
static constexpr int   TRAIL = 6;				// past positions kept for the trail
static constexpr float START_HEIGHT = 1.2f;		// thrown from the player's hands
static constexpr float SPEED = 16.0f;
static constexpr float LAUNCH_UP = 7.0f;		// it starts upwards: a short arc before homing
static constexpr float SPREAD = 4.0f;			// sideways push for the 2nd and 3rd dish
static constexpr float DELAY = 0.12f;			// between the dishes of one serve
static constexpr float TURN = 3.0f;				// how fast it turns to the boss at first...
static constexpr float TURN_GROW = 12.0f;		// ...and how much faster each second
static constexpr float MAX_FLIGHT = 2.5f;		// after this it lands anyway
static constexpr float DISH_SIZE = 0.9f;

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
	float    delay = 0.0f;		// > 0: not thrown yet
	float    flight = 0.0f;		// seconds in the air
	XMFLOAT3 position{};
	XMFLOAT3 velocity{};
	XMFLOAT4 color{};
	XMFLOAT3 trail[TRAIL]{};
	int      trailCount = 0;
};

static Dish g_Dishes[MAX_DISHES];
static int  g_TexPlate = -1, g_TexFood = -1, g_TexGlow = -1;

static bool GetTarget(XMFLOAT3* target)
{
	const GameEnemy* boss = EnemyManager_FindFirst(kEnemyType_Boss);
	if (!boss) { return false; }
	*target = boss->GetAABB().GetCenter();
	return true;
}

static bool HitsBoss(const XMFLOAT3& pos)
{
	const GameEnemy* boss = EnemyManager_FindFirst(kEnemyType_Boss);
	return boss && CollisionAABB(0.3f, 0.3f, 0.3f, pos).IsOverlap(boss->GetAABB());
}

static void Land(Dish& d)
{
	GameExplosion_Spawn(d.position);
	GameEvent_Post(kGameEvent_ServeLanded);
	d.active = false;
}

void ServeProjectile_Initialize()
{
	g_TexPlate = Texture_Load("fx/serve_plate", L"assets/textures/serve_plate.png");
	g_TexFood = Texture_Load("fx/serve_food", L"assets/textures/serve_food.png");
	g_TexGlow = Texture_Load("fx/serve_glow", L"assets/textures/serve_glow.png");
	for (Dish& d : g_Dishes)
	{
		d.active = false;
	}
}

void ServeProjectile_Finalize()
{
	for (Dish& d : g_Dishes)
	{
		d.active = false;
	}
}

void ServeProjectile_Update(float delta_time)
{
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
		if (!GetTarget(&target))
		{
			Land(d);
			continue;
		}

		const XMVECTOR pos = XMLoadFloat3(&d.position);
		const XMVECTOR wanted = XMVector3Normalize(XMLoadFloat3(&target) - pos) * SPEED;
		const float turn = std::min((TURN + TURN_GROW * d.flight) * delta_time, 1.0f);
		const XMVECTOR velocity = XMVectorLerp(XMLoadFloat3(&d.velocity), wanted, turn);
		XMStoreFloat3(&d.velocity, velocity);
		XMStoreFloat3(&d.position, pos + velocity * delta_time);
		d.flight += delta_time;

		// The trail
		for (int i = TRAIL - 1; i > 0; i--)
		{
			d.trail[i] = d.trail[i - 1];
		}
		d.trail[0] = d.position;
		d.trailCount = std::min(d.trailCount + 1, TRAIL);

		if (HitsBoss(d.position) || d.flight > MAX_FLIGHT)
		{
			Land(d);
		}
	}
}

void ServeProjectile_Draw()
{
	const Camera* camera = CameraManager_GetActive();
	const XMFLOAT3 front = camera ? camera->GetFront() : XMFLOAT3{ 0.0f, 0.0f, 1.0f };

	for (const Dish& d : g_Dishes)
	{
		if (!d.active || d.delay > 0.0f)
		{
			continue;
		}

		//The trail
		for (int i = 1; i < d.trailCount; i++)
		{
			const float k = 1.0f - (float)i / TRAIL;
			BillboardDrawParams glow;
			glow.size = { DISH_SIZE * 0.8f * k, DISH_SIZE * 0.8f * k };
			glow.color = { d.color.x, d.color.y, d.color.z, 0.6f * k };
			Billboard_Draw(g_TexGlow, d.trail[i], glow);
		}

		// The plate, and the food on it a little closer to the camera, so it is drawn on top.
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


void ServeProjectile_Throw(const FoodData & food, int index)
{
	Dish* d = nullptr;
	for (Dish& slot : g_Dishes)
	{
		if (!slot.active)
		{
			d = &slot;
			break;
		}

		if(!d)
		{
			GameEvent_Post(kGameEvent_ServeLanded);
			return;
		}

		const XMFLOAT3& player = GamePlayer_GetPosition();
		XMFLOAT3 target{};
		if (!GetTarget(&target))
		{
			target = { player.x, 0.0f, player.z + 5.0f };
		}

		XMVECTOR toBoss = XMVectorSet(target.x - player.x, 0.0f, target.z - player.z, 0.0f);
		toBoss = XMVector3Normalize(toBoss);
		const XMVECTOR side = XMVector3Cross(XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), toBoss);
		const float push = (index == 0) ? 0.0f : ((index % 2 == 1 ? SPREAD : -SPREAD));
		const XMVECTOR velocity = toBoss * (SPEED * 0.5f) + XMVectorSet(0.0f, LAUNCH_UP, 0.0f, 0.0f) + side * push;
	
		*d = Dish{};
		d->active = true;
		d->delay = index * DELAY;
		d->position = { player.x, player.y + START_HEIGHT, player.z };
		XMStoreFloat3(&d->velocity, velocity);

		const int taste = StrongestTaste(food);
		d->color = (taste >= 0) ? kTasteColor[taste] : XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f };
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
