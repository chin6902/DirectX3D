/*============================================================================
Contents   :  [cook_spot.h]

Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#ifndef COOK_SPOT_H
#define COOK_SPOT_H

#include <DirectXMath.h>

void CookSpot_Initialize();
void CookSpot_Finalize();
void CookSpot_Update(float delta_time);
void CookSpot_Draw();

void CookSpot_Spawn(const DirectX::XMFLOAT3& player, const DirectX::XMFLOAT3& boss);
void CookSpot_Remove();

bool CookSpot_IsActive();
bool CookSpot_IsPlayerInside();
const DirectX::XMFLOAT3& CookSpot_GetPosition();

#endif
