/*============================================================================
Contents   :  [cook_spot.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <random>

#include "cook_spot.h"
#include "config.h"
#include "circle_shadow.h"
#include "texture.h"
#include "render_state.h"
#include "game_player.h"

using namespace DirectX;

static constexpr float RADIUS = 2.0f;			
static constexpr float MIN_DISTANCE = 10.0f;	
static constexpr float MAX_DISTANCE = 14.0f;
static constexpr float BOSS_SPACE = 8.0f;
static constexpr float FIELD_RADIUS = STAGE_RADIUS - RADIUS;	
static constexpr int   TRIES = 40;

static std::mt19937 g_Random{ std::random_device{}() };
static int      g_TextureID = -1;
static bool     g_Active = false;
static XMFLOAT3 g_Position = { 0.0f, 0.0f, 0.0f };
static float    g_Time = 0.0f;

static float DistanceXZ(const XMFLOAT3& a, const XMFLOAT3& b)
{
	const float dx = a.x - b.x, dz = a.z - b.z;
	return sqrtf(dx * dx + dz * dz);
}

void CookSpot_Initialize()
{
	g_TextureID = Texture_Load("fx/cook_ring", L"assets/textures/cook_ring.png");
	g_Active = false;
}

void CookSpot_Finalize()
{
	g_Active = false;
}

void CookSpot_Update(float delta_time)
{
	g_Time += delta_time;
}

void CookSpot_Spawn(const XMFLOAT3& player, const XMFLOAT3& boss)
{
	std::uniform_real_distribution<float> angle(0.0f, 6.2831853f);
	std::uniform_real_distribution<float> distance(MIN_DISTANCE, MAX_DISTANCE);

	// Random spots around the player until one is inside the field and away from the boss.
	XMFLOAT3 spot = player;
	for (int i = 0; i < TRIES; i++)
	{
		const float a = angle(g_Random), d = distance(g_Random);
		spot = { player.x + cosf(a) * d, 0.0f, player.z + sinf(a) * d };
		const bool inField = DistanceXZ(spot, { 0.0f, 0.0f, 0.0f }) <= FIELD_RADIUS;
		if (inField && DistanceXZ(spot, boss) >= BOSS_SPACE)
		{
			break;
		}
	}
	// Even after many bad tries, it must stay on the field.
	const float r = DistanceXZ(spot, { 0.0f, 0.0f, 0.0f });
	if (r > FIELD_RADIUS)
	{
		spot.x *= FIELD_RADIUS / r;
		spot.z *= FIELD_RADIUS / r;
	}

	g_Position = spot;
	g_Active = true;
}

void CookSpot_Remove()
{
	g_Active = false;
}

bool CookSpot_IsActive()
{
	return g_Active;
}

bool CookSpot_IsPlayerInside()
{
	return g_Active && DistanceXZ(GamePlayer_GetPosition(), g_Position) <= RADIUS;
}

const XMFLOAT3& CookSpot_GetPosition()
{
	return g_Position;
}

void CookSpot_Draw()
{
	if (!g_Active)
	{
		return;
	}

	const float pulse = 1.0f + 0.06f * sinf(g_Time * 5.0f);
	const float size = RADIUS * 2.0f;
	const float glow = CookSpot_IsPlayerInside() ? 1.0f : 0.75f;

	CircleShadow_DrawDecal(g_TextureID, g_Position, { size * 1.25f, size * 1.25f }, { 1.0f, 0.5f, 0.1f, 0.35f * glow });
	CircleShadow_DrawDecal(g_TextureID, g_Position, { size * pulse, size * pulse }, { 1.0f, 0.75f, 0.2f, 0.9f * glow });

	RenderState_Set3D();
}
