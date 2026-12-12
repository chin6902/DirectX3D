/*============================================================================
Contents   :  [render_target.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/12
-----------------------------------------------------------------------------

============================================================================*/
#include "render_target.h"
#include "direct3d.h"

using namespace std;

bool RenderTarget_Create(RenderTarget& rt, const string& label, unsigned int width, unsigned int height,
	DXGI_FORMAT format, bool bDepth)
{
	ID3D11Device* pDevice = Direct3D_GetDevice();

	rt.width = width;
	rt.height = height;

	// カラー：描き込み先（RENDER_TARGET）＋ あとでシェーダーで読む（SHADER_RESOURCE）
	D3D11_TEXTURE2D_DESC td{};
	td.Width = width;
	td.Height = height;
	td.MipLevels = 1;
	td.ArraySize = 1;
	td.Format = format;
	td.SampleDesc.Count = 1;
	td.Usage = D3D11_USAGE_DEFAULT;
	td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

	HRESULT hr = pDevice->CreateTexture2D(&td, nullptr, &rt.pTexture);

	if (SUCCEEDED(hr))
	{
		hr = pDevice->CreateRenderTargetView(rt.pTexture, nullptr, &rt.pRTV);
	}

	if (SUCCEEDED(hr))
	{
		hr = pDevice->CreateShaderResourceView(rt.pTexture, nullptr, &rt.pSRV);
	}

	// 深度：バックバッファの深度は使い回さない（サイズとサンプル数が一致しないと使えない）
	if (SUCCEEDED(hr) && bDepth)
	{
		D3D11_TEXTURE2D_DESC dd = td;
		dd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;

		hr = pDevice->CreateTexture2D(&dd, nullptr, &rt.pDepthTexture);

		if (SUCCEEDED(hr))
		{
			hr = pDevice->CreateDepthStencilView(rt.pDepthTexture, nullptr, &rt.pDSV);
		}
	}

	if (FAILED(hr))
	{
		MessageBoxA(nullptr, label.c_str(), "レンダーターゲットの作成に失敗しました", MB_OK | MB_ICONERROR);
		RenderTarget_Release(rt);
		return false;
	}

	// テクスチャマネージャーに登録 
	rt.texture_id = Texture_Register(label, rt.pSRV);

	return rt.texture_id != TEXTURE_INVALID_ID;
}

void RenderTarget_Release(RenderTarget& rt)
{
	Texture_Release(rt.texture_id); // マネージャーの分（int& なので -1 に戻る）

	SAFE_RELEASE(rt.pDSV);
	SAFE_RELEASE(rt.pDepthTexture);
	SAFE_RELEASE(rt.pSRV);          // 自分の分
	SAFE_RELEASE(rt.pRTV);
	SAFE_RELEASE(rt.pTexture);

	rt.width = 0;
	rt.height = 0;
}

void RenderTarget_Begin(RenderTarget& rt, const float clearColor[4])
{
	if (!rt.pRTV)
	{
		return;
	}

	ID3D11DeviceContext* pContext = Direct3D_GetDeviceContext();

	// 自分のテクスチャが入力（SRV）に残っていると書き込めない → 先に全部外す
	ID3D11ShaderResourceView* nullSRV[8] = {};
	pContext->PSSetShaderResources(0, 8, nullSRV);

	pContext->OMSetRenderTargets(1, &rt.pRTV, rt.pDSV);

	// ビューポートはこのターゲットのサイズに合わせる
	D3D11_VIEWPORT vp{};
	vp.Width = (float)rt.width;
	vp.Height = (float)rt.height;
	vp.MaxDepth = 1.0f;
	pContext->RSSetViewports(1, &vp);

	pContext->ClearRenderTargetView(rt.pRTV, clearColor);

	if (rt.pDSV)
	{
		pContext->ClearDepthStencilView(rt.pDSV, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
	}
}

void RenderTarget_End()
{
	Direct3D_SetBackBuffer();
}