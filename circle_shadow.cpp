/*============================================================================
Contents   :  [circle_shadow.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/08
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>

#include "circle_shadow.h"
#include "direct3d.h"
#include "texture.h"
#include "sampler.h"
#include "shader_constant.h"
#include "render_state.h"
#include "shader_manager.h"

using namespace DirectX;

struct Vertex
{
	XMFLOAT3 position;
	XMFLOAT2 uv;
};
static int g_TextureID{ -1 };
static constexpr int NUM_VERTEX{ 4 };

static ID3D11Buffer* g_pVertexBuffer{ nullptr };

void CircleShadow_Initialize()
{
	// 地面に寝かせる：XY ではなく XZ 平面（y = 0）、三角形ストリップ順
	Vertex v[NUM_VERTEX]{
		{ { -0.5f, 0.0f, -0.5f },{ 0.0f, 1.0f } },  // 手前左
		{ { -0.5f, 0.0f,  0.5f },{ 0.0f, 0.0f } },  // 奥左
		{ { 0.5f, 0.0f, -0.5f },{ 1.0f, 1.0f } },  // 手前右
		{ { 0.5f, 0.0f,  0.5f },{ 1.0f, 0.0f } },  // 奥右
	};

	D3D11_BUFFER_DESC bd{
		.ByteWidth = sizeof(Vertex) * NUM_VERTEX,
		.Usage = D3D11_USAGE_IMMUTABLE,
		.BindFlags = D3D11_BIND_VERTEX_BUFFER,
	};
	D3D11_SUBRESOURCE_DATA sd{ .pSysMem = v };

	Direct3D_GetDevice()->CreateBuffer(&bd, &sd, &g_pVertexBuffer);

	g_TextureID = Texture_Load("fx/circle_shadow", L"assets/textures/shadow.png");
}

void CircleShadow_Finalize()
{
	SAFE_RELEASE(g_pVertexBuffer);
}

void CircleShadow_Draw(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT2& scale)
{
	CircleShadow_DrawDecal(g_TextureID, position, scale, { 0.0f, 0.0f, 0.0f, 0.3f });
}

void CircleShadow_DrawDecal(int texture_id, const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT2& scale, const DirectX::XMFLOAT4& color)
{
	RenderState_SetDepth(kDepth_ReadOnly);
	RenderState_SetBlend(kBlend_Alpha);
	RenderState_SetCull(kCull_None);
	Sampler_SetFilter(kSamplerFilter_Linear, kSamplerAddress_Clamp);
	ShaderManager_Bind(kShader_Billboard);

	ID3D11DeviceContext* ctx = Direct3D_GetDeviceContext();
	UINT stride = sizeof(Vertex);
	UINT offset = 0;
	ctx->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);
	ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	static constexpr float LIFT{ 0.01f };

	XMMATRIX world =
		XMMatrixScaling(scale.x, 1.0f, scale.y) *
		XMMatrixTranslation(position.x, position.y + LIFT, position.z);

	ShaderConstant_Get3D().SetColor(color);
	ShaderConstant_Get3D().SetWorldMatrix(world);
	ShaderConstant_Get3D().SetUVMatrix(XMMatrixIdentity());
	ShaderConstant_Get3D().Bind();
	Texture_SetTexture(texture_id);

	ctx->Draw(NUM_VERTEX, 0);

	ShaderConstant_Get3D().SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
}
