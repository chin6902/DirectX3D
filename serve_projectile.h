/*============================================================================
Contents   :  [serve_projectile.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#ifndef SERVE_PROJECTILE_H
#define SERVE_PROJECTILE_H

#include "FoodData.h"

void ServeProjectile_Initialize();
void ServeProjectile_Finalize();
void ServeProjectile_Update(float delta_time);		
void ServeProjectile_Draw();						

void ServeProjectile_Throw(const FoodData& food, int index);
bool ServeProjectile_IsFlying();

#endif
