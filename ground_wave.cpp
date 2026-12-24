/*============================================================================
Contents   :  [ground_wave.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/22
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <DirectXMath.h>

#include "ground_wave.h"
#include "game_player.h"
#include "game_battle.h"
#include "collider.h"

#ifdef _DEBUG
#include "collision3d_debug.h"
#endif

using namespace DirectX;

static constexpr int   MAX_WAVES = 2;
static constexpr float SPEED = 10.0f;		// how fast the ring runs outwards (units/s)
static constexpr float HEIGHT = 2.2f;		// crest height near the boss
static constexpr float WIDTH = 1.0f;		// half width of the crest
static constexpr float RIPPLE = 0.4f;		// a smaller ripple behind the crest (x HEIGHT)
static constexpr float RISE = 1.5f;			// the ring grows to full height over its first 1.5 units
static constexpr float MAX_RADIUS = 20.0f;	// flat again by here (just past the stage edge, 18)
static constexpr float HIT_FROM = 0.75f;	// the top part of the crest hurts: from 75 % of its height up
static constexpr float HARMLESS = 0.3f;		// a crest lower than this looks flat and does nothing
static constexpr float BACK = 0.25f;		// how thick the back half of the tube is (1 = same as the front)

struct Wave
{
	bool  active = false;
	float x = 0.0f;
	float z = 0.0f;
	float radius = 0.0f;
	bool  hitPlayer = false;	// one hit per wave
};

struct CrestRow
{
	float offset;
	float share;
	bool  hurts;
};
static const CrestRow kCrests[] =
{
	{ 0.0f,           1.0f,    true },	// the main crest
	{ -2.0f * WIDTH,  RIPPLE,  false },	// a smaller ripple behind it: only for show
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

// How high the main crest is now: grows in at the start, fades out as it spreads
static float CrestHeight(const Wave& w)
{
	const float fade = std::max(1.0f - w.radius / MAX_RADIUS, 0.0f);
	const float rise = std::min(w.radius / RISE, 1.0f);
	return HEIGHT * fade * rise;
}

static float WaveHeight(const Wave& w, float x, float z)
{
	const float dx = x - w.x;
	const float dz = z - w.z;
	const float off = sqrtf(dx * dx + dz * dz) - w.radius;		// + outside the ring, - inside

	float h = 0.0f;
	for (const CrestRow& row : kCrests)
	{
		h += row.share * Bump(off - row.offset);
	}
	return CrestHeight(w) * h;
}

// The part of a crest above HIT_DEPTH, as a round tube along the ring.
// Its cross-section is the circle through the crest's top and the two points
// where the crest is HIT_DEPTH high, so it follows the hill's shape.
static bool CrestCollider(const Wave& w, const CrestRow& row, Collider* out)
{
	const float crest = CrestHeight(w) * row.share;
	if (!row.hurts || crest < HARMLESS)
	{
		return false;
	}
	// Where Bump(off) == HIT_FROM: half the width of the part that hurts
	const float band = WIDTH / XM_PI * acosf(2.0f * HIT_FROM - 1.0f);
	const float top = crest * (1.0f - HIT_FROM);

	// Circle through (-band, 0), (0, top), (band, 0): centre height and radius
	const float centre = (top * top - band * band) / (2.0f * top);
	const float front = top - centre;

	// Slimmer at the back: a smaller circle, moved outwards so the front edge and the top stay put
	const float slim = front * (1.0f + BACK) * 0.5f;
	const float ring = std::max(w.radius + row.offset + front - slim, 0.0f);

	*out = Collider_Ring(w.x, w.z, ring, ring, top - slim, top - slim, slim);
	return true;
}

static bool HitsPlayer(const Wave& w, const Collider& player)
{
	for (const CrestRow& row : kCrests)
	{
		Collider c;
		if (CrestCollider(w, row, &c) && Collider_Overlap(player, c))
		{
			return true;
		}
	}
	return false;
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
	const Collider player = GamePlayer_GetCollider();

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

		// Your body against the crest: jumping over it doesn't hurt
		if (!w.hitPlayer && HitsPlayer(w, player))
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
// Debug view: the tube of each crest that can hurt. No tube = too low to hurt.
void GroundWave_DebugDraw()
{
	for (const Wave& w : g_Waves)
	{
		if (!w.active)
		{
			continue;
		}
		for (const CrestRow& row : kCrests)
		{
			Collider c;
			if (CrestCollider(w, row, &c))
			{
				Collision3D_Debug_Add(c);
			}
		}
	}
}
#endif
