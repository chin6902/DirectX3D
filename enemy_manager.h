/*============================================================================
Contents   :  [enemy_manager.h]
              
Author     : Chin Qing You
LastUpdate : 2026/11/26
-----------------------------------------------------------------------------

============================================================================*/
#ifndef ENEMY_MANAGER_H
#define ENEMY_MANAGER_H

#include <DirectXMath.h>
#include "enemy_type.h"

class GameEnemy;

void EnemyManager_Initialize();
void EnemyManager_Finalize();

void EnemyManager_Update(float delta_time);
void EnemyManager_Draw();
void EnemyManager_DrawEffects();
void EnemyManager_CleanUp();

GameEnemy* EnemyManager_Spawn(EnemyType type, const DirectX::XMFLOAT3& position);
GameEnemy* EnemyManager_FindFirst(EnemyType type);

int EnemyManager_GetCount();
GameEnemy* EnemyManager_Get(int index);

#endif
