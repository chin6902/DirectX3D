/*============================================================================
Contents   :  [serve_projectile.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#ifndef SERVE_PROJECTILE_H
#define SERVE_PROJECTILE_H

#include "FoodData.h"

void Projectile_Initialize();
void Projectile_Finalize();
void Projectile_Update(float delta_time);		
void Projectile_Draw();						

void Projectile_Serve(const FoodData& food, int index);
bool Projectile_IsFlying();

#endif
