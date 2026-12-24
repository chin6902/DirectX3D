/*============================================================================
Contents   :  [mesh_field.cpp]

Author     : Chin Qing You
LastUpdate : 2026/10/20
-----------------------------------------------------------------------------
// use a common rasterizer state and depth stencil state(class)
============================================================================*/
#include <d3d11.h>
#include <DirectXMath.h>
#include <cmath>
#include <cstring>
#include <vector>

#include "mesh_field.h"
#include "config.h"
#include "direct3d.h"
#include "shader_constant.h"
#include "debug_ostream.h"
#include "texture.h"
#include "render_state.h"

using namespace DirectX;

static ID3D11Buffer* g_pVertexBuffer{ nullptr };
static ID3D11Buffer* g_pIndexBuffer{ nullptr };

struct Vertex
{
	XMFLOAT3 position;
	XMFLOAT3 normal;
	XMFLOAT4 color;
	XMFLOAT2 uv;
};

static Vertex* g_pVertices{ nullptr };
static int   g_NumVertex{ 0 };
static float g_StepX{ 1.0f };
static bool  g_Deformed{ false };

static int g_NumIndex{ 0 };

void MeshField_Initialize(float grid_width, float grid_depth, int h_count, int v_count, float radius)
{
	const int NUM_VERTEX_H = h_count + 1;
	const int NUM_VERTEX_V = v_count + 1;
	const int NUM_VERTEX = NUM_VERTEX_H * NUM_VERTEX_V;

	g_NumIndex = h_count * v_count * 6;

	if (h_count <= 0 || v_count <= 0 || NUM_VERTEX > 65536) return;

	D3D11_BUFFER_DESC bd{
		.ByteWidth = sizeof(Vertex) * NUM_VERTEX,
		.Usage = D3D11_USAGE_DYNAMIC,
		.BindFlags = D3D11_BIND_VERTEX_BUFFER,
		.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE
	};

	Vertex* pV = new Vertex[NUM_VERTEX];
	std::vector<bool> outside(NUM_VERTEX, false);

	const float START_X = grid_width * h_count * -0.5f;
	const float START_Z = grid_depth * v_count * 0.5f;

	for (int z = 0; z < NUM_VERTEX_V; z++)
	{
		for (int x = 0; x < NUM_VERTEX_H; x++)
		{
			const int INDEX = z * NUM_VERTEX_H + x;
			float POS_X = START_X + grid_width * x;
			float POS_Z = START_Z - grid_depth * z;

			// Round field: pull every vertex outside the circle back onto its edge
			const float r = sqrtf(POS_X * POS_X + POS_Z * POS_Z);
			if (radius > 0.0f && r > radius)
			{
				POS_X *= radius / r;
				POS_Z *= radius / r;
				outside[INDEX] = true;
			}
			pV[INDEX].position = { POS_X, 0.0f, POS_Z };
			pV[INDEX].normal = { 0.0f, 1.0f, 0.0f };
			pV[INDEX].color = { 1.0f, 1.0f, 1.0f, 1.0f };
			pV[INDEX].uv = { POS_X - START_X, START_Z - POS_Z };
		}
	}

	D3D11_SUBRESOURCE_DATA sd{
		.pSysMem = pV
	};

	Direct3D_GetDevice()->CreateBuffer(&bd, &sd, &g_pVertexBuffer);

	g_pVertices = pV;
	g_NumVertex = NUM_VERTEX;
	g_StepX = grid_width;
	g_Deformed = false;

	D3D11_BUFFER_DESC ibd{
		.ByteWidth = sizeof(unsigned short) * g_NumIndex,
		.Usage = D3D11_USAGE_IMMUTABLE,
		.BindFlags = D3D11_BIND_INDEX_BUFFER,
		.CPUAccessFlags = 0
	};

	unsigned short* pI = new unsigned short[g_NumIndex];

	// pI index data 
	int n = 0;
	for (int z = 0; z < v_count; z++)
	{
		for (int x = 0; x < h_count; x++)
		{
			if (n + 6 > g_NumIndex) break;

			const unsigned short v0 = (unsigned short)(z * NUM_VERTEX_H + x);
			const unsigned short v1 = (unsigned short)(z * NUM_VERTEX_H + x + 1);
			const unsigned short v2 = (unsigned short)((z + 1) * NUM_VERTEX_H + x);
			const unsigned short v3 = (unsigned short)((z + 1) * NUM_VERTEX_H + x + 1);

			// A triangle with all 3 corners outside the circle has nothing left to show
			if (!(outside[v0] && outside[v1] && outside[v2]))
			{
				pI[n++] = v0; pI[n++] = v1; pI[n++] = v2;  // triangle 1
			}
			if (!(outside[v1] && outside[v3] && outside[v2]))
			{
				pI[n++] = v1; pI[n++] = v3; pI[n++] = v2;  // triangle 2
			}
		}
	}

	g_NumIndex = n;		// a round field uses fewer triangles
	ibd.ByteWidth = sizeof(unsigned short) * g_NumIndex;
	sd.pSysMem = pI;
	Direct3D_GetDevice()->CreateBuffer(&ibd, &sd, &g_pIndexBuffer);

	delete[] pI;
}

void MeshField_Finalize()
{
	delete[] g_pVertices;
	g_pVertices = nullptr;
	g_NumVertex = 0;
	SAFE_RELEASE(g_pVertexBuffer);
	SAFE_RELEASE(g_pIndexBuffer);
}

void MeshField_Deform(float (*height)(float x, float z))
{
	if (!g_pVertices || (!height && !g_Deformed))
	{
		return;		
	}

	const float e = g_StepX;
	for (int i = 0; i < g_NumVertex; i++)
	{
		Vertex& v = g_pVertices[i];
		const float x = v.position.x;
		const float z = v.position.z;
		if (!height)
		{
			v.position.y = 0.0f;
			v.normal = { 0.0f, 1.0f, 0.0f };
			continue;
		}
		v.position.y = height(x, z);

		// Slope from the neighbours on each side -> the normal, so the light shades the hill
		const float sx = (height(x + e, z) - height(x - e, z)) / (2.0f * e);
		const float sz = (height(x, z + e) - height(x, z - e)) / (2.0f * e);
		XMStoreFloat3(&v.normal, XMVector3Normalize(XMVectorSet(-sx, 1.0f, -sz, 0.0f)));
	}

	D3D11_MAPPED_SUBRESOURCE mapped{};
	if (SUCCEEDED(Direct3D_GetDeviceContext()->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		memcpy(mapped.pData, g_pVertices, sizeof(Vertex) * g_NumVertex);
		Direct3D_GetDeviceContext()->Unmap(g_pVertexBuffer, 0);
	}
	g_Deformed = (height != nullptr);
}

void MeshField_Draw()
{
	RenderState_Set3D();

	ShaderConstant_Get3D().SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });

	ShaderConstant_Get3D().SetWorldMatrix(XMMatrixIdentity());

	UINT stride = sizeof(Vertex);
	UINT offset = 0;
	Direct3D_GetDeviceContext()->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

	Direct3D_GetDeviceContext()->IASetIndexBuffer(g_pIndexBuffer, DXGI_FORMAT_R16_UINT, 0);

	Direct3D_GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	Direct3D_GetDeviceContext()->DrawIndexed(g_NumIndex, 0, 0);
}
