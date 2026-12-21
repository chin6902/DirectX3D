/*============================================================================
Contents   :  [projectile.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#ifndef SERVE_PROJECTILE_H
#define SERVE_PROJECTILE_H

#include <DirectXMath.h>
#include "FoodData.h"

void Projectile_Initialize();
void Projectile_Finalize();
void Projectile_Update(float delta_time);		
void Projectile_Draw();						

void Projectile_Serve(const FoodData& food, int index);
void Projectile_Spit(const FoodData& food, const DirectX::XMFLOAT3& from, const DirectX::XMFLOAT3& to);
bool Projectile_IsFlying();

#endif
