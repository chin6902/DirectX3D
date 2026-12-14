/*============================================================================
Contents   :  [circle_shadow.h]

Author     : Chin Qing You
LastUpdate : 2026/12/08
-----------------------------------------------------------------------------

============================================================================*/
#ifndef CIRCLE_SHADOW_H
#define CIRCLE_SHADOW_H

#include <DirectXMath.h>
#include "shader_constant.h"

void CircleShadow_Initialize();
void CircleShadow_Finalize();

void CircleShadow_Draw(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT2& scale = { 1.0f, 1.0f });

void CircleShadow_DrawDecal(int texture_id, const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT2& scale, const DirectX::XMFLOAT4& color);

#endif
