/*============================================================================
Contents   :  [render_target.h]

Author     : Chin Qing You
LastUpdate : 2026/12/12
-----------------------------------------------------------------------------

============================================================================*/
#ifndef RENDER_TARGET_H
#define RENDER_TARGET_H

#include <d3d11.h>
#include <string>

#include "texture.h"

struct RenderTarget
{
	ID3D11Texture2D* pTexture{ nullptr };
	ID3D11RenderTargetView* pRTV{ nullptr };   // 描き込み用
	ID3D11ShaderResourceView* pSRV{ nullptr }; // シェーダーで読む用

	ID3D11Texture2D* pDepthTexture{ nullptr };
	ID3D11DepthStencilView* pDSV{ nullptr };   // 深度（bDepth = false なら nullptr）

	unsigned int width = 0;
	unsigned int height = 0;
	int texture_id = TEXTURE_INVALID_ID;       // テクスチャマネージャーでのID
};

bool RenderTarget_Create(RenderTarget& rt, const std::string& label, unsigned int width, unsigned int height,
	DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM, bool bDepth = true);
void RenderTarget_Release(RenderTarget& rt);

void RenderTarget_Begin(RenderTarget& rt, const float clearColor[4]);
// バックバッファに戻す
void RenderTarget_End();

#endif