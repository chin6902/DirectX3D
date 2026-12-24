/*============================================================================
Contents   :  [enemy_boss.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/07
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <memory>
#include "enemy_boss.h"
#include "model.h"
#include "game_explosion.h"
#include "game_player.h"
#include "game_battle.h"
#include "game_event.h"

#ifdef _DEBUG
#include "collision3d_debug.h"
#endif

using namespace DirectX;

static constexpr float BOSS_MODEL_SCALE = 0.01f;    
static constexpr int   BOSS_BODY_HP = 1;      
static MODEL* s_pModel{ nullptr };

class BossIdle : public State<EnemyBoss>
{
public:
	void Update(EnemyBoss& boss, float delta_time) override
	{
		boss.FacePlayer();
		boss.ApplyPhysics(delta_time);
	}
	const char* GetName() const override { return "Idle"; }
};

class BossDefeated : public State<EnemyBoss>
{
public:
	void Enter(EnemyBoss& boss) override
	{
		boss.Explode();
		boss.Hide();
	}
	void Update(EnemyBoss& /*boss*/, float /*delta_time*/) override {}
	const char* GetName() const override { return "Defeated"; }
};

// ============================================================

EnemyBoss::EnemyBoss(const XMFLOAT3& position) : GameEnemy(position, BOSS_BODY_HP)
{
	m_Machine.ChangeState(std::make_unique<BossIdle>());

	m_DefeatedListener = GameEvent_Subscribe(kGameEvent_BossDefeated, [this]()
	{
		m_Machine.ChangeState(std::make_unique<BossDefeated>());
	});
}

EnemyBoss::~EnemyBoss()
{
	GameEvent_Unsubscribe(m_DefeatedListener);
}

bool EnemyBoss::LoadResources()
{
	s_pModel = ModelLoad("assets/models/chef_walrus.fbx", BOSS_MODEL_SCALE, false);
	return s_pModel != nullptr;
}

void EnemyBoss::UnloadResources()
{
	if (s_pModel)
	{
		ModelRelease(s_pModel);
		s_pModel = nullptr;
	}
}

void EnemyBoss::Update(float delta_time)
{
	m_Machine.Update(delta_time);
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

	XMMATRIX w =
		XMMatrixTranslation(-c.x, aabb.GetHalfHeight() - c.y, -c.z) *
		XMMatrixRotationY(m_Angle - XM_PI) *
		XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);

	ModelDraw(s_pModel, w);

#ifdef _DEBUG
	Collision3D_Debug_Add(GetColliders());
#endif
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