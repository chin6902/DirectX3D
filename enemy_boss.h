/*============================================================================
Contents   :  [enemy_boss.h]

Author     : Chin Qing You
LastUpdate : 2026/12/07
-----------------------------------------------------------------------------

============================================================================*/
#ifndef ENEMY_BOSS_H
#define ENEMY_BOSS_H

#include "game_enemy.h"
#include "state_machine.h"

class EnemyBoss : public GameEnemy
{
public:
	explicit EnemyBoss(const DirectX::XMFLOAT3& position);
	~EnemyBoss();

	static bool LoadResources();
	static void UnloadResources();

	void Update(float delta_time) override;
	void Draw() const override;

	void TakeDamage(int /*damage*/) override {}

	EnemyType GetType() const override { return kEnemyType_Boss; }
	CollisionAABB GetAABBAt(const DirectX::XMFLOAT3& position) const override;

	const char* GetStateName() const override { return m_Machine.GetStateName(); }

	void FacePlayer();
	void ApplyPhysics(float delta_time) { MoveWithCollision(delta_time); }
	void Explode();
	void Hide() { m_Visible = false; }

private:
	StateMachine<EnemyBoss> m_Machine{ *this };
	float m_Angle{};
	bool  m_Visible{ true };
	int   m_DefeatedListener{ 0 };
};

#endif