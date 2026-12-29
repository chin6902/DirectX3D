/*============================================================================
Contents   :  [pot_attack.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/23
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <iterator>
#include <random>

#include "pot_attack.h"
#include "config.h"
#include "model.h"
#include "texture.h"
#include "circle_shadow.h"
#include "render_state.h"
#include "collider.h"
#include "game_player.h"
#include "game_battle.h"
#include "game_explosion.h"
#include "game_audio.h"

#ifdef _DEBUG
#include "collision3d_debug.h"
#endif

using namespace DirectX;

static constexpr float MODEL_SCALE = 0.01f;
static constexpr int   MAX_DROPS = 128;
static constexpr int   MAX_ROLLS = 16;

// --- falling ---
static constexpr float WARN_TIME = 1.4f;		// from the first shadow to the landing
static constexpr float FALL_TIME = 0.2f;		// the drop itself, at the end of WARN_TIME
static constexpr float HOVER_HEIGHT = 4.0f;		// where the pot waits before it drops
static constexpr float APPEAR_TIME = 0.2f;		// grows from nothing to full size
static constexpr float SHAKE_TIME = 0.4f;		// trembles just before it drops
static constexpr float DROP_HEIGHT = 12.0f;
static constexpr float DROP_RADIUS = 1.3f;		// the bowl or the pot's body, never a handle
static constexpr float SHADOW_START = 0.3f;		// the shadow starts at 30 % of its size
static constexpr float BOSS_CLEAR = 4.5f;		// nothing falls closer than this to the boss

// --- hunt + scatter ---
static constexpr float RAIN_TIME = 4.0f;
static constexpr float RAIN_EVERY = 0.25f;
static constexpr float RAIN_JITTER = 0.15f;
static constexpr int   HUNT_EVERY = 3;			// every 3rd one falls on the player
static constexpr float MIN_GAP = 3.0f;

// --- checkerboard ---
static constexpr float CELL = 4.0f;
static constexpr float WAVE2_DELAY = WARN_TIME + 0.2f;

// --- rolling ---
static constexpr float ROLL_RADIUS = 1.3f;
static constexpr float ROLL_HALF_LENGTH = 1.56f;	// the pot lies across its path: 3.1 wide
static constexpr float ROLL_FIRST = 4.5f;			// the two middle paths pass beside the boss
static constexpr float ROLL_SPACING = 6.5f;
static constexpr float ROLL_SPEED = 17.0f;
static constexpr float ROLL_WARN = 1.2f;			// = frame 45 of the "swing" clip
static constexpr float ROLL_WAVE2 = ROLL_WARN + STAGE_RADIUS / ROLL_SPEED;
static constexpr float PATH_ALPHA = 0.3f;

static const char* const kDropFiles[] =
{
	"assets/models/pot.fbx",
	"assets/models/pan_fry.fbx",
	"assets/models/pan_egg.fbx",
	"assets/models/pan_wok.fbx",
};
static constexpr int DROP_MODELS = (int)std::size(kDropFiles);
static const char* const ROLL_FILE = "assets/models/stockpot.fbx";

enum DropKind
{
	kDrop_Fixed,		// position set at the start (checkerboard)
	kDrop_Hunt,			// on the player, read when its turn comes
	kDrop_Scatter,		// a random free spot, picked when its turn comes
};

struct Drop
{
	bool  active = false;
	int   kind = kDrop_Fixed;
	int   model = 0;
	float turn = 0.0f;		// which way the handle points
	float wait = 0.0f;		// > 0: not on the ground yet
	float time = 0.0f;		// since its shadow appeared
	float x = 0.0f;
	float z = 0.0f;
};

struct Roll
{
	bool  active = false;
	bool  alongZ = true;	// true: rolls along z, the lane is an x value
	int   wave = 1;
	float wait = 0.0f;		// > 0: not shown yet
	float time = 0.0f;		// since its path appeared (warning, then rolling)
	float lane = 0.0f;
	float half = 0.0f;		// half the path's length inside the stage
	float dir = 1.0f;		// +1 / -1 along the path
	bool  hit = false;		// one hit per pot
};

struct Arrival
{
	float size;			// 0 -> 1 as it pops in
	float height;		// above its landing spot
	float tremble;		// a small angle, back and forth
	float fall;			// 0 = still waiting, 1 = landed
};

static Arrival GetArrival(float time, float land_time)
{
	const float fall_start = land_time - FALL_TIME;
	const float nervous = std::clamp((time - (fall_start - SHAKE_TIME)) / SHAKE_TIME, 0.0f, 1.0f);

	Arrival a{};
	a.size = std::clamp(time / APPEAR_TIME, 0.01f, 1.0f);
	a.fall = std::clamp((time - fall_start) / FALL_TIME, 0.0f, 1.0f);
	a.height = HOVER_HEIGHT * (1.0f - a.fall * a.fall);		// speeds up as it falls
	a.tremble = (a.fall > 0.0f) ? 0.0f : 0.15f * nervous * sinf(time * 50.0f);
	return a;
}

static Drop   g_Drops[MAX_DROPS];
static Roll   g_Rolls[MAX_ROLLS];
static int    g_RollWave = 0;
static MODEL* g_pDropModels[DROP_MODELS]{};
static MODEL* g_pRollModel{ nullptr };
static int    g_TexRing = -1;
static int    g_TexFill = -1;
static int    g_TexWhite = -1;
static std::mt19937 g_Rng{ 20261217 };

static float Random01()
{
	return std::uniform_real_distribution<float>(0.0f, 1.0f)(g_Rng);
}

static void HurtPlayer(float x, float z)
{
	if (GamePlayer_TakeHit({ x, 0.0f, z }))
	{
		Battle_DamagePlayer(1.0f);
	}
}

// ============================================================
// Falling pots and pans
// ============================================================
static void AddDrop(int kind, float wait, float x, float z)
{
	for (Drop& d : g_Drops)
	{
		if (!d.active)
		{
			d = Drop{};
			d.active = true;
			d.kind = kind;
			d.model = std::min((int)(Random01() * DROP_MODELS), DROP_MODELS - 1);
			d.turn = Random01() * XM_2PI;
			d.wait = wait;
			d.x = x;
			d.z = z;
			return;
		}
	}
}

static bool FarFromOthers(const Drop& self)
{
	for (const Drop& d : g_Drops)
	{
		if (&d == &self || !d.active || d.wait > 0.0f)
		{
			continue;
		}
		const float dx = d.x - self.x;
		const float dz = d.z - self.z;
		if (dx * dx + dz * dz < MIN_GAP * MIN_GAP)
		{
			return false;
		}
	}
	return true;
}

// Decides where a hunt or scatter pot falls, at the moment its turn comes
static void Place(Drop& d)
{
	if (d.kind == kDrop_Hunt)
	{
		const XMFLOAT3& p = GamePlayer_GetPosition();
		d.x = p.x;
		d.z = p.z;
	}
	else if (d.kind == kDrop_Scatter)
	{
		const float inner = BOSS_CLEAR * BOSS_CLEAR;
		const float outer = STAGE_RADIUS * STAGE_RADIUS;
		for (int tries = 0; tries < 20; tries++)
		{
			const float r = sqrtf(inner + (outer - inner) * Random01());
			const float a = Random01() * XM_2PI;
			d.x = r * cosf(a);
			d.z = r * sinf(a);
			if (FarFromOthers(d))
			{
				break;
			}
		}
	}
}

// The whole column the pot falls through, so a jump doesn't save you
static Collider DropCollider(const Drop& d)
{
	return Collider_Cylinder({ d.x, 0.0f, d.z }, DROP_RADIUS, DROP_HEIGHT);
}

static void UpdateDrop(Drop& d, float delta_time)
{
	if (d.wait > 0.0f)
	{
		d.wait -= delta_time;
		if (d.wait <= 0.0f)
		{
			Place(d);
		}
		return;
	}

	d.time += delta_time;
	if (d.time >= WARN_TIME)
	{
		GameExplosion_Spawn({ d.x, 0.5f, d.z });
		GameAudio_Play(SND_POT_LAND);
		if (Collider_Overlap(GamePlayer_GetCollider(), DropCollider(d)))
		{
			HurtPlayer(d.x, d.z);
		}
		d.active = false;
	}
}

// ============================================================
// Rolling pots
// ============================================================
static float RollDistance(const Roll& r)
{
	return ROLL_SPEED * std::max(r.time - ROLL_WARN, 0.0f);
}

// The middle of the pot, one radius above the ground
static XMFLOAT3 RollPosition(const Roll& r)
{
	const float along = r.dir * (RollDistance(r) - r.half);
	return r.alongZ ? XMFLOAT3{ r.lane, ROLL_RADIUS, along } : XMFLOAT3{ along, ROLL_RADIUS, r.lane };
}

static Collider RollCollider(const Roll& r)
{
	const float half_x = r.alongZ ? ROLL_HALF_LENGTH : ROLL_RADIUS;
	const float half_z = r.alongZ ? ROLL_RADIUS : ROLL_HALF_LENGTH;
	return Collider_Box(RollPosition(r), half_x, ROLL_RADIUS, half_z);
}

static void UpdateRoll(Roll& r, float delta_time)
{
	if (r.wait > 0.0f)
	{
		r.wait -= delta_time;
		return;
	}

	g_RollWave = std::max(g_RollWave, r.wave);
	const bool warned = r.time < ROLL_WARN;
	r.time += delta_time;
	if (r.time < ROLL_WARN)
	{
		return;
	}
	if (warned)
	{
		GameAudio_Play(SND_ROLL);
	}
	if (RollDistance(r) > r.half * 2.0f + ROLL_RADIUS)
	{
		r.active = false;		// out the other side
		return;
	}
	if (!r.hit && Collider_Overlap(GamePlayer_GetCollider(), RollCollider(r)))
	{
		r.hit = true;
		const XMFLOAT3 at = RollPosition(r);
		HurtPlayer(at.x, at.z);
	}
}

static void AddRoll(int wave, bool alongZ, float wait, float lane, float dir)
{
	for (Roll& r : g_Rolls)
	{
		if (!r.active)
		{
			r = Roll{};
			r.active = true;
			r.alongZ = alongZ;
			r.wave = wave;
			r.wait = wait;
			r.lane = lane;
			r.half = sqrtf(STAGE_RADIUS * STAGE_RADIUS - lane * lane);
			r.dir = dir;
			return;
		}
	}
}

// One wave: evenly spaced paths on both sides of the boss, all rolling the same way
static void AddRollWave(int wave, bool alongZ, float wait)
{
	const float dir = (Random01() < 0.5f) ? 1.0f : -1.0f;
	for (float lane = ROLL_FIRST; lane < STAGE_RADIUS; lane += ROLL_SPACING)
	{
		AddRoll(wave, alongZ, wait, lane, dir);
		AddRoll(wave, alongZ, wait, -lane, dir);
	}
}

// ============================================================
// Patterns
// ============================================================
static void StartHuntScatter()
{
	const int count = (int)(RAIN_TIME / RAIN_EVERY);
	for (int i = 0; i < count; i++)
	{
		const int kind = (i % HUNT_EVERY == HUNT_EVERY - 1) ? kDrop_Hunt : kDrop_Scatter;
		AddDrop(kind, i * RAIN_EVERY + Random01() * RAIN_JITTER + 0.001f, 0.0f, 0.0f);
	}
}

static void StartChecker()
{
	const int n = (int)(STAGE_RADIUS / CELL);
	for (int i = -n; i <= n; i++)
	{
		for (int j = -n; j <= n; j++)
		{
			const float x = i * CELL;
			const float z = j * CELL;
			const float r = sqrtf(x * x + z * z);
			if (r > STAGE_RADIUS - 1.0f || r < BOSS_CLEAR)
			{
				continue;
			}
			const bool second = ((i + j) & 1) != 0;		// odd tiles fall in wave 2
			AddDrop(kDrop_Fixed, second ? WAVE2_DELAY : 0.001f, x, z);
		}
	}
}

static void StartRoll()
{
	g_RollWave = 0;
	AddRollWave(1, true, 0.0f);
	AddRollWave(2, false, ROLL_WAVE2);
}

using StartPattern = void(*)();
static const StartPattern kPatterns[kPotPattern_Max] =
{
	StartHuntScatter,
	StartChecker,
	StartRoll,
};

void PotAttack_Stop()
{
	for (Drop& d : g_Drops)
	{
		d.active = false;
	}
	for (Roll& r : g_Rolls)
	{
		r.active = false;
	}
	g_RollWave = 0;
}

void PotAttack_Initialize()
{
	for (int i = 0; i < DROP_MODELS; i++)
	{
		g_pDropModels[i] = ModelLoad(kDropFiles[i], MODEL_SCALE, false);
	}
	g_pRollModel = ModelLoad(ROLL_FILE, MODEL_SCALE, false);

	g_TexRing = Texture_Load("fx/warn_ring", L"assets/textures/cook_ring.png");
	g_TexFill = Texture_Load("fx/warn_fill", L"assets/textures/shadow.png");
	g_TexWhite = Texture_Load("fx/white", L"assets/textures/white.png");
	PotAttack_Stop();
}

void PotAttack_Finalize()
{
	PotAttack_Stop();
	for (MODEL*& model : g_pDropModels)
	{
		if (model)
		{
			ModelRelease(model);
			model = nullptr;
		}
	}
	if (g_pRollModel)
	{
		ModelRelease(g_pRollModel);
		g_pRollModel = nullptr;
	}
}

void PotAttack_Start(int pattern)
{
	if (pattern >= 0 && pattern < kPotPattern_Max)
	{
		kPatterns[pattern]();
	}
}

bool PotAttack_IsActive()
{
	for (const Drop& d : g_Drops)
	{
		if (d.active) return true;
	}
	for (const Roll& r : g_Rolls)
	{
		if (r.active) return true;
	}
	return false;
}

int PotAttack_GetRollWave()
{
	return g_RollWave;
}

void PotAttack_Update(float delta_time)
{
	for (Drop& d : g_Drops)
	{
		if (d.active)
		{
			UpdateDrop(d, delta_time);
		}
	}
	for (Roll& r : g_Rolls)
	{
		if (r.active)
		{
			UpdateRoll(r, delta_time);
		}
	}
}

void PotAttack_DrawDecals()
{
	for (const Drop& d : g_Drops)
	{
		if (!d.active || d.wait > 0.0f)
		{
			continue;
		}
		// The outline is the whole danger zone; the shadow grows to meet it
		const float k = d.time / WARN_TIME;
		const float full = DROP_RADIUS * 2.0f;
		const float shadow = full * (SHADOW_START + (1.0f - SHADOW_START) * k);
		const XMFLOAT3 at = { d.x, 0.0f, d.z };
		CircleShadow_DrawDecal(g_TexRing, at, { full, full }, { 1.0f, 0.2f, 0.1f, 0.35f + 0.3f * k });
		CircleShadow_DrawDecal(g_TexFill, at, { shadow, shadow }, { 0.25f, 0.0f, 0.0f, 0.35f + 0.45f * k });
	}

	for (const Roll& r : g_Rolls)
	{
		if (!r.active || r.wait > 0.0f)
		{
			continue;
		}
		// The whole path as one faint red strip, as wide as the pot is long
		const float width = ROLL_HALF_LENGTH * 2.0f;
		const float length = r.half * 2.0f;
		const XMFLOAT3 at = r.alongZ ? XMFLOAT3{ r.lane, 0.0f, 0.0f } : XMFLOAT3{ 0.0f, 0.0f, r.lane };
		const XMFLOAT2 size = r.alongZ ? XMFLOAT2{ width, length } : XMFLOAT2{ length, width };
		CircleShadow_DrawDecal(g_TexWhite, at, size, { 1.0f, 0.2f, 0.1f, PATH_ALPHA });
	}
	RenderState_Set3D();
}

static void DrawDrop(const Drop& d)
{
	const float fall = d.time - (WARN_TIME - FALL_TIME);
	if (d.wait > 0.0f)
	{
		return;
	}
	const float fall_start = WARN_TIME - FALL_TIME;
	const float f = std::clamp((d.time - fall_start) / FALL_TIME, 0.0f, 1.0f);		// 0 = still waiting, 1 = landed
	const float size = std::clamp(d.time / APPEAR_TIME, 0.01f, 1.0f);
	const float y = HOVER_HEIGHT * (1.0f - f * f);		// speeds up as it falls

	// Trembles until it drops
	const float nervous = (f > 0.0f) ? 0.0f : std::clamp((d.time - (fall_start - SHAKE_TIME)) / SHAKE_TIME, 0.0f, 1.0f);
	const float tilt = 0.15f * nervous * sinf(d.time * 50.0f);

	ModelDraw(g_pDropModels[d.model],
		XMMatrixScaling(size, size, size) * XMMatrixRotationZ(tilt) * XMMatrixRotationY(d.turn + f * 2.0f) * XMMatrixTranslation(d.x, y, d.z));

#ifdef _DEBUG
	Collision3D_Debug_Add(DropCollider(d));
#endif
}

static void DrawRoll(const Roll& r)
{
	if (r.wait > 0.0f)
	{
		return;
	}
	const Arrival a = GetArrival(r.time, ROLL_WARN);		// lands at the start of its path, then rolls at once
	const float angle = RollDistance(r) / ROLL_RADIUS;
	const float hop = std::max(ROLL_RADIUS, 1.64f * fabsf(sinf(angle)) + 0.30f * fabsf(cosf(angle)));	// over its own handles
	const float yaw = (r.alongZ ? 0.0f : XM_PIDIV2) + ((r.dir < 0.0f) ? XM_PI : 0.0f);
	const XMFLOAT3 at = RollPosition(r);
	ModelDraw(g_pRollModel,
		XMMatrixScaling(a.size, a.size, a.size) * XMMatrixRotationX(angle + a.tremble) *
		XMMatrixRotationY(yaw) * XMMatrixTranslation(at.x, hop + a.height, at.z));

#ifdef _DEBUG
	Collision3D_Debug_Add(RollCollider(r));
#endif
}

void PotAttack_DrawModels()
{
	for (const Drop& d : g_Drops)
	{
		if (d.active)
		{
			DrawDrop(d);
		}
	}
	for (const Roll& r : g_Rolls)
	{
		if (r.active)
		{
			DrawRoll(r);
		}
	}
}