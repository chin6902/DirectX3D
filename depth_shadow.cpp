/*============================================================================
Contents   :  [depth_shadow.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/12
-----------------------------------------------------------------------------

============================================================================*/
#include <cmath>

#include "depth_shadow.h"
#include "direct3d.h"
#include "texture.h"
#include "shader_manager.h"
#include "shader_constant.h"
#include "render_state.h"

using namespace DirectX;

struct ShadowBuffer
{
	XMFLOAT4X4 lightViewProj; // 転置して入れる
	float strength;           // 0 = 影なし, 1 = 真っ黒
	float bias;               // シャドウアクネ対策
	float pad[2];
};

static ID3D11Texture2D* g_pDepthTexture{ nullptr };
static ID3D11DepthStencilView* g_pDSV{ nullptr };
static ID3D11ShaderResourceView* g_pSRV{ nullptr };
static ID3D11SamplerState* g_pCompareSampler{ nullptr };
static ID3D11Buffer* g_pShadowBuffer{ nullptr };

static unsigned int g_Size{ 0 };
static int g_TextureID{ TEXTURE_INVALID_ID };
static XMFLOAT4X4 g_LightViewProj{};

// 調整用
static float g_Area{ 30.0f };      // ライトカメラが写す範囲（ワールド単位の幅・高さ）
static float g_Distance{ 20.0f };  // 中心からライトカメラまでの距離
static float g_Strength{ 0.31f };
static float g_Bias{ 0.0005f };

static constexpr float SHADOW_NEAR{ 0.1f };

// ライト行列・強さ・バイアスを b4 に入れる（影のパスと本番の両方で使う）
static void UploadShadowBuffer()
{
	ID3D11DeviceContext* pContext = Direct3D_GetDeviceContext();

	ShadowBuffer sb{};
	XMStoreFloat4x4(&sb.lightViewProj, XMMatrixTranspose(XMLoadFloat4x4(&g_LightViewProj)));
	sb.strength = g_Strength;
	sb.bias = g_Bias;
	pContext->UpdateSubresource(g_pShadowBuffer, 0, nullptr, &sb, 0, 0);

	pContext->VSSetConstantBuffers(4, 1, &g_pShadowBuffer);
	pContext->PSSetConstantBuffers(4, 1, &g_pShadowBuffer);
}

bool DepthShadow_Initialize(unsigned int size)
{
	ID3D11Device* pDevice = Direct3D_GetDevice();
	g_Size = size;

	// 深度テクスチャ：書く時は深度、読む時は数値 → 本体は TYPELESS
	D3D11_TEXTURE2D_DESC td{};
	td.Width = size;
	td.Height = size;
	td.MipLevels = 1;
	td.ArraySize = 1;
	td.Format = DXGI_FORMAT_R24G8_TYPELESS;
	td.SampleDesc.Count = 1;
	td.Usage = D3D11_USAGE_DEFAULT;
	td.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;

	HRESULT hr = pDevice->CreateTexture2D(&td, nullptr, &g_pDepthTexture);

	if (SUCCEEDED(hr))
	{
		D3D11_DEPTH_STENCIL_VIEW_DESC dsvd{};
		dsvd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;          // 書く時の見方
		dsvd.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
		hr = pDevice->CreateDepthStencilView(g_pDepthTexture, &dsvd, &g_pDSV);
	}

	if (SUCCEEDED(hr))
	{
		D3D11_SHADER_RESOURCE_VIEW_DESC srvd{};
		srvd.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;      
		srvd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		srvd.Texture2D.MipLevels = 1;
		hr = pDevice->CreateShaderResourceView(g_pDepthTexture, &srvd, &g_pSRV);
	}

	if (SUCCEEDED(hr))
	{
		D3D11_SAMPLER_DESC sd{};
		sd.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT; 
		sd.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
		sd.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
		sd.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
		sd.BorderColor[0] = 1.0f;
		sd.BorderColor[1] = 1.0f;
		sd.BorderColor[2] = 1.0f;
		sd.BorderColor[3] = 1.0f;
		sd.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
		sd.MaxLOD = D3D11_FLOAT32_MAX;
		hr = pDevice->CreateSamplerState(&sd, &g_pCompareSampler);
	}

	if (SUCCEEDED(hr))
	{
		D3D11_BUFFER_DESC bd{};
		bd.ByteWidth = sizeof(ShadowBuffer);
		bd.Usage = D3D11_USAGE_DEFAULT;
		bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		hr = pDevice->CreateBuffer(&bd, nullptr, &g_pShadowBuffer);
	}

	if (FAILED(hr))
	{
		MessageBoxA(nullptr, "DepthShadow_Initialize", "シャドウマップの作成に失敗しました", MB_OK | MB_ICONERROR);
		DepthShadow_Finalize();
		return false;
	}

	XMStoreFloat4x4(&g_LightViewProj, XMMatrixIdentity());

	// テクスチャマネージャーに登録（デバッグ表示用）
	g_TextureID = Texture_Register("rt/shadow", g_pSRV);

	return true;
}

void DepthShadow_Finalize()
{
	Texture_Release(g_TextureID);

	SAFE_RELEASE(g_pShadowBuffer);
	SAFE_RELEASE(g_pCompareSampler);
	SAFE_RELEASE(g_pSRV);
	SAFE_RELEASE(g_pDSV);
	SAFE_RELEASE(g_pDepthTexture);

	g_Size = 0;
}

void DepthShadow_Begin(const XMFLOAT3& lightDirection, const XMFLOAT3& center)
{
	if (!g_pDSV)
	{
		return;
	}

	ID3D11DeviceContext* pContext = Direct3D_GetDeviceContext();

	// --- 1. ライトカメラ（平行光なので正射影）---
	XMVECTOR dir = XMVector3Normalize(XMLoadFloat3(&lightDirection));
	XMVECTOR target = XMLoadFloat3(&center);
	XMVECTOR eye = target - dir * g_Distance;

	// 光が真下に近いと上方向 (0,1,0) と平行になり LookAt が壊れる → 別の上方向を使う
	XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
	if (fabsf(XMVectorGetY(dir)) > 0.99f)
	{
		up = XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
	}

	XMMATRIX view = XMMatrixLookAtLH(eye, target, up);
	XMMATRIX proj = XMMatrixOrthographicLH(g_Area, g_Area, SHADOW_NEAR, g_Distance * 2.0f);
	XMStoreFloat4x4(&g_LightViewProj, view * proj);

	// --- 2. ライト行列は専用の b4 へ（カメラの view / projection はそのまま）---
	UploadShadowBuffer();
	ShaderConstant_Get3D().Bind(); 

	// --- 3. 描画先：カラーなし、深度だけ ---
	// 前のフレームでシャドウマップを t1 に入れたまま → 外さないと書き込めない
	ID3D11ShaderResourceView* nullSRV[8] = {};
	pContext->PSSetShaderResources(0, 8, nullSRV);

	pContext->OMSetRenderTargets(0, nullptr, g_pDSV);

	D3D11_VIEWPORT vp{};
	vp.Width = (float)g_Size;
	vp.Height = (float)g_Size;
	vp.MaxDepth = 1.0f;
	pContext->RSSetViewports(1, &vp);

	pContext->ClearDepthStencilView(g_pDSV, D3D11_CLEAR_DEPTH, 1.0f, 0);

	// --- 4. 影専用シェーダー（頂点シェーダーだけ、ピクセルシェーダーなし）---
	ShaderManager_Bind(kShader_ShadowDepth);
	RenderState_Set3D();
}

void DepthShadow_End()
{
	Direct3D_SetBackBuffer(); // 深度バッファを外す（この後シェーダーで読むため）
}

void DepthShadow_Bind()
{
	if (!g_pSRV)
	{
		return;
	}

	ID3D11DeviceContext* pContext = Direct3D_GetDeviceContext();

	UploadShadowBuffer();
	pContext->PSSetShaderResources(1, 1, &g_pSRV);
	pContext->PSSetSamplers(1, 1, &g_pCompareSampler);
}

int DepthShadow_GetTextureID()
{
	return g_TextureID;
}

#ifdef _DEBUG
#include "imgui.h"

void DepthShadow_DrawDebugUI()
{
	ImGui::Begin("Shadow");
	ImGui::SliderFloat("Area", &g_Area, 5.0f, 80.0f);
	ImGui::SliderFloat("Distance", &g_Distance, 5.0f, 60.0f);
	ImGui::SliderFloat("Strength", &g_Strength, 0.0f, 1.0f);
	ImGui::SliderFloat("Bias", &g_Bias, 0.0f, 0.01f, "%.4f");
	ImGui::Image((ImTextureID)g_pSRV, ImVec2(256.0f, 256.0f)); // 赤いほど遠い（深度）
	ImGui::End();
}
#endif
