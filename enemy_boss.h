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
#include "model.h"
#include "FoodData.h"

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

	void ChangeState(std::unique_ptr<State<EnemyBoss>> next) { m_Machine.ChangeState(std::move(next)); }
	bool IsAwake() const { return m_Awake; }
	std::unique_ptr<State<EnemyBoss>> NextAttack();
	void SetSquash(float squash) { m_Squash = squash; }	// 0 normal .. 1 fully crouched
	void SetSway(float sway) { m_Sway = sway; }			// dizzy wobble, radians
	void SetHeight(float y) { m_Position.y = y; }
	void Slam();							// landing: shockwave + dust
	DirectX::XMFLOAT3 GetMouth() const;		// where spat dishes come from
	void DrawEffects() const override;

	void FacePlayer();
	void ApplyPhysics(float delta_time) { MoveWithCollision(delta_time); }
	void Explode();
	ColliderSet GetColliders() const override;
	void Hide() { m_Visible = false; }

private:
	void UpdateSpit(float delta_time);

	StateMachine<EnemyBoss> m_Machine{ *this };
	float m_Angle{};
	bool  m_Visible{ true };
	int   m_DefeatedListener{ 0 };
	int   m_ServeListener{ 0 };
	bool  m_Awake{ false };
	int   m_Attack{};
	float m_SpitTimer{};		// > 0: a missed dish comes back soon
	FoodData m_SpitFood{};
	float m_Squash{};
	float m_Sway{};
	float m_Clock{};
};

#endif
