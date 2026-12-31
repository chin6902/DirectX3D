/*============================================================================
Contents   :  [enemy_boss.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/07
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include "enemy_boss.h"
#include "model.h"
#include "texture.h"
#include "circle_shadow.h"
#include "billboard.h"
#include "game_explosion.h"
#include "game_player.h"
#include "game_battle.h"
#include "game_event.h"
#include "pot_attack.h"
#include "ground_wave.h"
#include "projectile.h"
#include "game_audio.h"

#ifdef _DEBUG
#include "collision3d_debug.h"
#endif

using namespace DirectX;

static constexpr float BOSS_MODEL_SCALE = 0.01f;
static constexpr int   BOSS_BODY_HP = 1;

static constexpr float FIRST_WAIT = 3.0f;		// after the first dish lands
static constexpr float CROUCH_TIME = 0.8f;		// the warning before the jump
static constexpr float JUMP_TIME = 1.0f;
static constexpr float JUMP_HEIGHT = 6.0f;
static constexpr float CHANCE_TIME = 5.0f;		// after the jump: CHANCE TIME (x2)
static constexpr float REST_TIME = 2.0f;		// after the pots: a short rest (x1.5)
static constexpr int   STAR_COUNT = 4;			// dizzy: they fly around the head
static constexpr float STAR_SIZE = 0.7f;
static constexpr float STAR_SPEED = 4.0f;
static constexpr float SPIT_WINDUP = 0.5f;		// from the miss to the spit
static constexpr float SPIT_PUFF = 0.5f;
static constexpr float SQUASH_Y = 0.35f;		// crouched: this much shorter
static constexpr float SQUASH_XZ = 0.2f;		// and this much wider

struct BossPart
{
	float bottom;
	float top;
	float radius;
};
static const BossPart kBossParts[] =
{
	{ 0.00f, 0.50f, 0.86f },	// body
	{ 0.40f, 1.00f, 0.60f },	// head and hat
};

static MODEL* s_pModel{ nullptr };
static int    s_TexRing{ -1 };
static int    s_TexStar{ -1 };

// ============================================================
// States
// ============================================================
class BossIdle : public State<EnemyBoss>
{
public:
	explicit BossIdle(float wait) : m_Wait(wait) {}

	void Update(EnemyBoss& boss, float delta_time) override
	{
		boss.FacePlayer();
		boss.ApplyPhysics(delta_time);

		m_Wait -= delta_time;
		if (m_Wait <= 0.0f)
		{
			boss.ChangeState(boss.NextAttack());
		}
	}
	const char* GetName() const override { return "Idle"; }

private:
	float m_Wait;
};

// Before the first serve lands the boss only watches (the player learns to cook first)
class BossWait : public State<EnemyBoss>
{
public:
	void Update(EnemyBoss& boss, float delta_time) override
	{
		boss.FacePlayer();
		boss.ApplyPhysics(delta_time);
		if (boss.IsAwake())
		{
			boss.ChangeState(std::make_unique<BossIdle>(FIRST_WAIT));
		}
	}
	const char* GetName() const override { return "Wait"; }
};

class BossRest : public State<EnemyBoss>
{
public:
	void Enter(EnemyBoss& /*boss*/) override { Battle_SetOpening(kOpening_Rest); }
	void Exit(EnemyBoss& boss) override
	{
		Battle_SetOpening(kOpening_None);
		boss.SetSquash(0.0f);
	}
	void Update(EnemyBoss& boss, float delta_time) override
	{
		m_Time += delta_time;
		boss.SetSquash(0.25f + 0.12f * sinf(m_Time * 7.0f));		// sits down and breathes deeply
		boss.ApplyPhysics(delta_time);
		if (m_Time >= REST_TIME)
		{
			boss.ChangeState(std::make_unique<BossIdle>(Battle_GetBossWait()));
		}
	}
	const char* GetName() const override { return "Rest (opening)"; }

private:
	float m_Time{};
};

// Stands still and calls down pots until the pattern is over
class BossChannel : public State<EnemyBoss>
{
public:
	explicit BossChannel(int pattern) : m_Pattern(pattern) {}

	void Enter(EnemyBoss& /*boss*/) override { PotAttack_Start(m_Pattern); }
	void Exit(EnemyBoss& boss) override { boss.SetSquash(0.0f); }
	void Update(EnemyBoss& boss, float delta_time) override
	{
		m_Time += delta_time;
		boss.FacePlayer();
		boss.ApplyPhysics(delta_time);
		boss.SetSquash(0.12f + 0.08f * sinf(m_Time * 12.0f));		// a quick pulse: "it's casting"
		if (!PotAttack_IsActive())
		{
			boss.ChangeState(std::make_unique<BossRest>());
		}
	}
	const char* GetName() const override { return "Channel"; }

private:
	int   m_Pattern;
	float m_Time{};
};

class BossChance : public State<EnemyBoss>
{
public:
	void Enter(EnemyBoss& /*boss*/) override { Battle_SetOpening(kOpening_Chance); }
	void Exit(EnemyBoss& boss) override
	{
		Battle_SetOpening(kOpening_None);
		boss.SetSway(0.0f);
	}
	void Update(EnemyBoss& boss, float delta_time) override
	{
		m_Time += delta_time;
		boss.SetSway(0.3f * sinf(m_Time * 7.0f));
		boss.ApplyPhysics(delta_time);
		if (m_Time >= CHANCE_TIME)
		{
			boss.ChangeState(std::make_unique<BossIdle>(Battle_GetBossWait()));
		}
	}
	const char* GetName() const override { return "Chance (opening)"; }

private:
	float m_Time{};
};

class BossJump : public State<EnemyBoss>
{
public:
	void Enter(EnemyBoss& /*boss*/) override { GameAudio_Play(SND_BOSS_JUMP); }
	void Update(EnemyBoss& boss, float delta_time) override
	{
		m_Time += delta_time;
		const float u = std::min(m_Time / JUMP_TIME, 1.0f);
		boss.SetHeight(4.0f * JUMP_HEIGHT * u * (1.0f - u));		// the same bump as the serves' arch
		if (u >= 1.0f)
		{
			boss.SetHeight(0.0f);
			boss.Slam();
			boss.ChangeState(std::make_unique<BossChance>());
		}
	}
	const char* GetName() const override { return "Jump"; }

private:
	float m_Time{};
};

class BossCrouch : public State<EnemyBoss>
{
public:
	void Exit(EnemyBoss& boss) override { boss.SetSquash(0.0f); }
	void Update(EnemyBoss& boss, float delta_time) override
	{
		m_Time += delta_time;
		boss.FacePlayer();
		boss.ApplyPhysics(delta_time);
		boss.SetSquash(std::min(m_Time / CROUCH_TIME, 1.0f));
		if (m_Time >= CROUCH_TIME)
		{
			boss.ChangeState(std::make_unique<BossJump>());
		}
	}
	const char* GetName() const override { return "Crouch"; }

private:
	float m_Time{};
};

class BossDefeated : public State<EnemyBoss>
{
public:
	void Enter(EnemyBoss& boss) override
	{
		PotAttack_Stop();
		boss.Explode();
		boss.Hide();
	}
	void Update(EnemyBoss& /*boss*/, float /*delta_time*/) override {}
	const char* GetName() const override { return "Defeated"; }
};

// ============================================================

using MakeAttack = std::unique_ptr<State<EnemyBoss>>(*)();
struct AttackRow
{
	MakeAttack make;
	float      unlockBelow;		// boss HP share, 1 = from the start
};

static const AttackRow kAttacks[] =
{
	{ []() -> std::unique_ptr<State<EnemyBoss>> { return std::make_unique<BossChannel>(kPotPattern_HuntScatter); }, 1.00f },
	{ []() -> std::unique_ptr<State<EnemyBoss>> { return std::make_unique<BossChannel>(kPotPattern_Checker); },     0.80f },
	{ []() -> std::unique_ptr<State<EnemyBoss>> { return std::make_unique<BossChannel>(kPotPattern_Roll); },        0.65f },
	{ []() -> std::unique_ptr<State<EnemyBoss>> { return std::make_unique<BossCrouch>(); },                         0.50f },	// jump + shockwave
};

// ============================================================

EnemyBoss::EnemyBoss(const XMFLOAT3& position) : GameEnemy(position, BOSS_BODY_HP)
{
	m_Machine.ChangeState(std::make_unique<BossWait>());

	m_DefeatedListener = GameEvent_Subscribe(kGameEvent_BossDefeated, [this]()
		{
			m_Machine.ChangeState(std::make_unique<BossDefeated>());
		});

	m_ServeListener = GameEvent_Subscribe(kGameEvent_ServeDone, [this]()
		{
			m_Awake = true;
			if (const FoodData* food = Battle_GetSpitBack())
			{
				m_SpitTimer = SPIT_WINDUP;
				m_SpitFood = *food;
			}
		});
}

EnemyBoss::~EnemyBoss()
{
	GameEvent_Unsubscribe(m_DefeatedListener);
	GameEvent_Unsubscribe(m_ServeListener);
}

bool EnemyBoss::LoadResources()
{
	s_pModel = ModelLoad("assets/models/chef_walrus.fbx", BOSS_MODEL_SCALE, false);
	s_TexRing = Texture_Load("fx/warn_ring", L"assets/textures/cook_ring.png");
	s_TexStar = Texture_Load("fx/star", L"assets/textures/star.png");
	return s_pModel != nullptr;
}

void EnemyBoss::UnloadResources()
{
	if (s_pModel)
	{
		ModelRelease(s_pModel);
		s_pModel = nullptr;
	}
	Texture_Release(s_TexRing);
	Texture_Release(s_TexStar);
}

void EnemyBoss::Update(float delta_time)
{
	m_Clock += delta_time;
	m_Machine.Update(delta_time);
	UpdateSpit(delta_time);
}

// Not a state: a missed dish comes back at once, also in the middle of an attack
void EnemyBoss::UpdateSpit(float delta_time)
{
	if (m_SpitTimer <= 0.0f || !m_Visible)
	{
		return;
	}
	m_SpitTimer -= delta_time;
	if (m_SpitTimer <= 0.0f)
	{
		GameAudio_Play(SND_SPIT);
		Projectile_Spit(m_SpitFood, GetMouth(), GamePlayer_GetPosition());
	}
}

std::unique_ptr<State<EnemyBoss>> EnemyBoss::NextAttack()
{
	// The next unlocked row from where we left off (row 0 is always unlocked)
	const Health& hp = Battle_GetBossHealth();
	const float share = (hp.max > 0.0f) ? hp.current / hp.max : 1.0f;
	const int count = (int)std::size(kAttacks);
	for (int i = 0; i < count; i++)
	{
		const int row = (m_Attack + i) % count;
		if (share <= kAttacks[row].unlockBelow)
		{
			m_Attack = (row + 1) % count;
			return kAttacks[row].make();
		}
	}
	m_Attack = 1;
	return kAttacks[0].make();
}

void EnemyBoss::Slam()
{
	GroundWave_Start(m_Position.x, m_Position.z);
	GameAudio_Play(SND_BOSS_SLAM);
	GameExplosion_Spawn({ m_Position.x + 2.0f, m_Position.y + 0.3f, m_Position.z });
	GameExplosion_Spawn({ m_Position.x - 2.0f, m_Position.y + 0.3f, m_Position.z });
}

XMFLOAT3 EnemyBoss::GetMouth() const
{
	const CollisionAABB aabb = GetAABB();
	const XMFLOAT3 c = aabb.GetCenter();
	return { c.x + sinf(m_Angle) * aabb.GetHalfWidth(), c.y + aabb.GetHalfHeight() * 0.4f, c.z + cosf(m_Angle) * aabb.GetHalfDepth() };
}

void EnemyBoss::FacePlayer()
{
	const XMFLOAT3& player = GamePlayer_GetPosition();
	const float dx = player.x - m_Position.x;
	const float dz = player.z - m_Position.z;
	if (dx * dx + dz * dz > 0.0001f)
	{
		m_Angle = atan2f(dx, dz);
	}
}

void EnemyBoss::Explode()
{
	const XMFLOAT3 c = GetAABB().GetCenter();
	GameExplosion_Spawn(c);
	GameExplosion_Spawn({ c.x + 1.0f, c.y + 0.5f, c.z });
	GameExplosion_Spawn({ c.x - 1.0f, c.y + 1.0f, c.z });
}

void EnemyBoss::Draw() const
{
	if (!s_pModel || !m_Visible)
	{
		return;
	}

	const CollisionAABB& aabb = s_pModel->AABB;
	const XMFLOAT3& c = aabb.GetCenter();

	// Crouch: flatter and wider, so the jump reads before it happens
	const float puff = (m_SpitTimer > 0.0f) ? SPIT_PUFF * (1.0f - m_SpitTimer / SPIT_WINDUP) : 0.0f;
	const float squash = std::min(m_Squash + puff, 1.0f);
	const float sy = 1.0f - SQUASH_Y * squash;
	const float sxz = 1.0f + SQUASH_XZ * squash;

	XMMATRIX w =
		XMMatrixTranslation(-c.x, aabb.GetHalfHeight() - c.y, -c.z) *
		XMMatrixScaling(sxz, sy, sxz) *
		XMMatrixRotationZ(m_Sway) *
		XMMatrixRotationY(m_Angle - XM_PI) *
		XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);

	ModelDraw(s_pModel, w);

#ifdef _DEBUG
	Collision3D_Debug_Add(GetColliders());
#endif
}

ColliderSet EnemyBoss::GetColliders() const
{
	const CollisionAABB box = GetAABB();
	const float height = box.GetHalfHeight() * 2.0f * (1.0f - SQUASH_Y * m_Squash);	// squashes with the crouch
	const float half = std::min(box.GetHalfWidth(), box.GetHalfDepth()) * (1.0f + SQUASH_XZ * m_Squash);

	ColliderSet set;
	for (const BossPart& p : kBossParts)
	{
		const DirectX::XMFLOAT3 feet = { m_Position.x, m_Position.y + height * p.bottom, m_Position.z };
		set.Add(Collider_Capsule(feet, height * (p.top - p.bottom), half * p.radius));
	}
	return set;
}

void EnemyBoss::DrawEffects() const
{
	if (!m_Visible || !Battle_IsOpening())
	{
		return;
	}
	// The opening: a ring around the boss's feet; CHANCE TIME is bigger, gold and pulses faster
	const bool chance = (Battle_GetOpening() == kOpening_Chance);
	const float pulse = 1.0f + (chance ? 0.12f * sinf(m_Clock * 14.0f) : 0.05f * sinf(m_Clock * 6.0f));
	const float size = GetAABB().GetHalfWidth() * 2.0f * (chance ? 2.0f : 1.4f) * pulse;
	const XMFLOAT4 color = chance ? XMFLOAT4{ 1.0f, 0.85f, 0.2f, 0.95f } : XMFLOAT4{ 0.5f, 0.8f, 1.0f, 0.7f };
	CircleShadow_DrawDecal(s_TexRing, { m_Position.x, 0.0f, m_Position.z }, { size, size }, color);

	if (!chance)
	{
		return;
	}
	const CollisionAABB box = GetAABB();
	const float top = box.GetCenter().y + box.GetHalfHeight() + 0.2f;
	const float radius = box.GetHalfWidth() * 0.9f;
	for (int i = 0; i < STAR_COUNT; i++)
	{
		const float a = m_Clock * STAR_SPEED + XM_2PI * i / STAR_COUNT;
		const float y = top + 0.15f * sinf(a * 2.0f);
		Billboard_Draw(s_TexStar, { m_Position.x + cosf(a) * radius, y, m_Position.z + sinf(a) * radius }, XMFLOAT2{ STAR_SIZE, STAR_SIZE });
	}
}

CollisionAABB EnemyBoss::GetAABBAt(const XMFLOAT3& position) const
{
	if (!s_pModel) return { 1.5f, 1.5f, 1.5f, position };

	const CollisionAABB& aabb = s_pModel->AABB;
	const float half_xz = std::min(aabb.GetHalfWidth(), aabb.GetHalfDepth());

	XMFLOAT3 center = position;
	center.y += aabb.GetHalfHeight();

	return CollisionAABB(half_xz, aabb.GetHalfHeight(), half_xz, center);
}
