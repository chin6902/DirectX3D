/*============================================================================
Contents   :  [depth_shadow.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/12
-----------------------------------------------------------------------------

============================================================================*/
#ifndef DEPTH_SHADOW_H
#define DEPTH_SHADOW_H

#include <DirectXMath.h>

bool DepthShadow_Initialize(unsigned int size = 2048);
void DepthShadow_Finalize();

void DepthShadow_Begin(const DirectX::XMFLOAT3& lightDirection, const DirectX::XMFLOAT3& center);

void DepthShadow_End();

void DepthShadow_Bind();

int DepthShadow_GetTextureID(); 

#ifdef _DEBUG
void DepthShadow_DrawDebugUI();  // 調整用スライダー + シャドウマップのプレビュー
#endif

#endif
