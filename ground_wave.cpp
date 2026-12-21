/*============================================================================
Contents   :  [ground_wave.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/21
-----------------------------------------------------------------------------

============================================================================*/
#include "ground_wave.h"

#include <algorithm>
#include <cmath>
#include <DirectXMath.h>

#include "game_player.h"
#include "game_battle.h"

#include "collision3d_debug.h"

using namespace DirectX;

static constexpr int   MAX_WAVES = 2;
static constexpr float SPEED = 9.0f;		// how fast the ring runs outwards (units/s)
static constexpr float HEIGHT = 2.2f;		// crest height near the boss
static constexpr float WIDTH = 1.0f;		// half width of the crest
static constexpr float RIPPLE = 0.4f;		// a smaller ripple behind the crest (x HEIGHT)
static constexpr float RISE = 1.5f;			// the ring grows to full height over its first 1.5 units
static constexpr float MAX_RADIUS = 30.0f;	// flat again by here
static constexpr float HIT_DEPTH = 0.6f;	// hurts when the ground is this far above the player's feet

struct Wave
{
	bool  active = false;
	float x = 0.0f;
	float z = 0.0f;
	float radius = 0.0f;
	bool  hitPlayer = false;	// one hit per wave
};

static Wave g_Waves[MAX_WAVES];

// 1 at 0, down to 0 at +-WIDTH, a smooth cosine hill
static float Bump(float x)
{
	if (fabsf(x) >= WIDTH)
	{
		return 0.0f;
	}
	return 0.5f * (1.0f + cosf(XM_PI * x / WIDTH));
}

static float WaveHeight(const Wave& w, float x, float z)
{
	const float dx = x - w.x;
	const float dz = z - w.z;
	const float off = sqrtf(dx * dx + dz * dz) - w.radius;		// + outside the ring, - inside
	const float fade = std::max(1.0f - w.radius / MAX_RADIUS, 0.0f);
	const float rise = std::min(w.radius / RISE, 1.0f);
	return HEIGHT * fade * rise * (Bump(off) + RIPPLE * Bump(off + 2.0f * WIDTH));
}

void GroundWave_Initialize()
{
	for (Wave& w : g_Waves)
	{
		w.active = false;
	}
}

void GroundWave_Finalize()
{
	GroundWave_Initialize();
}

void GroundWave_Update(float delta_time)
{
	const XMFLOAT3& player = GamePlayer_GetPosition();

	for (Wave& w : g_Waves)
	{
		if (!w.active)
		{
			continue;
		}
		w.radius += SPEED * delta_time;
		if (w.radius > MAX_RADIUS + 3.0f * WIDTH)
		{
			w.active = false;
			continue;
		}

		//standing in the crest hurts, jumping over it doesn't
		if (!w.hitPlayer && WaveHeight(w, player.x, player.z) - player.y > HIT_DEPTH)
		{
			w.hitPlayer = true;
			if (GamePlayer_TakeHit({ w.x, 0.0f, w.z }))
			{
				Battle_DamagePlayer(1.0f);
			}
		}
	}
}

void GroundWave_Start(float x, float z)
{
	for (Wave& w : g_Waves)
	{
		if (!w.active)
		{
			w = Wave{ true, x, z, 0.0f, false };
			return;
		}
	}
}

bool GroundWave_IsActive()
{
	for (const Wave& w : g_Waves)
	{
		if (w.active)
		{
			return true;
		}
	}
	return false;
}

float GroundWave_HeightAt(float x, float z)
{
	float h = 0.0f;
	for (const Wave& w : g_Waves)
	{
		if (w.active)
		{
			h += WaveHeight(w, x, z);
		}
	}
	return h;
}

#ifdef _DEBUG
void GroundWave_DebugDraw()
{
	for (const Wave& w : g_Waves)
	{
		if (!w.active)
		{
			continue;
		}
		const float fade = std::max(1.0f - w.radius / MAX_RADIUS, 0.0f);
		const float rise = std::min(w.radius / RISE, 1.0f);
		const float crest = HEIGHT * fade * rise;
		if (crest <= HIT_DEPTH)
		{
			continue;
		}

		// Where Bump(off) * crest > HIT_DEPTH: |off| < band
		const float band = WIDTH / XM_PI * acosf(2.0f * HIT_DEPTH / crest - 1.0f);
		const float top = crest - HIT_DEPTH;	// feet below this height get hit
		const int count = std::clamp((int)(XM_2PI * w.radius / (band * 2.0f)), 8, 96);
		for (int i = 0; i < count; i++)
		{
			const float a = XM_2PI * i / count;
			const XMFLOAT3 c = { w.x + cosf(a) * w.radius, top * 0.5f, w.z + sinf(a) * w.radius };
			Collision3D_Debug_Add(CollisionAABB(band, top * 0.5f, band, c));
		}
	}
}
#endif
