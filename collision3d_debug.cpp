/*============================================================================
Contents   :  [collision3d_debug.cpp]

Author     : Chin Qing You
LastUpdate : 2026/11/10
-----------------------------------------------------------------------------

============================================================================*/
#include <DirectXMath.h>
#include "debug_mode.h"
#include <cstring>
#include <algorithm>

#include "collision3d_debug.h"
#include "direct3d.h"
#include "render_state.h"

using namespace DirectX;

constexpr unsigned int LINE_COUNT_MAX{ 10000 };

static ID3D11Buffer* g_pVertexBuffer{ nullptr };
static ID3D11DepthStencilState* g_pDepthStateOff{ nullptr };
static XMFLOAT3 g_LineBuffer[LINE_COUNT_MAX * 2]{};
static unsigned int g_LineCount{ 0 };
static bool g_Enabled{ true };

void Collision3D_Debug_Initialize()
{
    D3D11_BUFFER_DESC bd{
            .ByteWidth = sizeof(XMFLOAT3) * LINE_COUNT_MAX * 2,
            .Usage = D3D11_USAGE_DYNAMIC,
            .BindFlags = D3D11_BIND_VERTEX_BUFFER,
            .CPUAccessFlags = D3D11_CPU_ACCESS_WRITE
    };

    Direct3D_GetDevice()->CreateBuffer(&bd, nullptr, &g_pVertexBuffer);

    g_LineCount = 0;
}

void Collision3D_Debug_Finalize()
{
    SAFE_RELEASE(g_pVertexBuffer);
}

static void AddLine(const XMFLOAT3& a, const XMFLOAT3& b)
{
    if (g_LineCount >= LINE_COUNT_MAX) { return; }   

    XMFLOAT3* v = &g_LineBuffer[g_LineCount * 2];
    v[0] = a;
    v[1] = b;
    g_LineCount++;
}

void Collision3D_Debug_Add(const CollisionAABB& aabb)
{
    if (!g_Enabled || !DebugMode_IsActive()) { return; }

    const XMFLOAT3& c = aabb.GetCenter();
    const float hx = aabb.GetHalfWidth();
    const float hy = aabb.GetHalfHeight();
    const float hz = aabb.GetHalfDepth();

    // 8 corners: bottom 4 (y-), then top 4 (y+)
    const XMFLOAT3 p[8] = {
        { c.x - hx, c.y - hy, c.z - hz },   // 0 bottom front-left
        { c.x + hx, c.y - hy, c.z - hz },   // 1 bottom front-right
        { c.x + hx, c.y - hy, c.z + hz },   // 2 bottom back-right
        { c.x - hx, c.y - hy, c.z + hz },   // 3 bottom back-left
        { c.x - hx, c.y + hy, c.z - hz },   // 4 top front-left
        { c.x + hx, c.y + hy, c.z - hz },   // 5 top front-right
        { c.x + hx, c.y + hy, c.z + hz },   // 6 top back-right
        { c.x - hx, c.y + hy, c.z + hz },   // 7 top back-left
    };

    // 12 edges as corner index pairs
    static constexpr int EDGE[12][2] = {
        {0,1},{1,2},{2,3},{3,0},   // bottom square
        {4,5},{5,6},{6,7},{7,4},   // top square
        {0,4},{1,5},{2,6},{3,7},   // vertical pillars
    };

    for (const auto& e : EDGE)
    {
        AddLine(p[e[0]], p[e[1]]);
    }
}

// A flat circle at height y, with more segments the bigger it is
static void AddCircle(float x, float y, float z, float radius)
{
    if (radius <= 0.0f) { return; }

    const int segments = std::clamp((int)(radius * 8.0f), 12, 96);
    for (int i = 0; i < segments; i++)
    {
        const float a0 = XM_2PI * i / segments;
        const float a1 = XM_2PI * (i + 1) / segments;
        AddLine({ x + cosf(a0) * radius, y, z + sinf(a0) * radius },
            { x + cosf(a1) * radius, y, z + sinf(a1) * radius });
    }
}

// A footprint edge (radius r) drawn as circles that follow the rounding:
// the straight part from y0 to y1, then the rounded caps above and below
static void AddRoundedEdge(const Collider& c, float r, float outward)
{
    static constexpr float kSteps[] = { 0.0f, 0.5f, 0.866f };	// sin of 0, 30 and 60 degrees
    for (float s : kSteps)
    {
        if (s > 0.0f && c.round <= 0.0f) { break; }

        const float cos_ = sqrtf(1.0f - s * s);
        const float radius = r + outward * c.round * cos_;
        AddCircle(c.x, c.y0 - c.round * s, c.z, radius);
        if (c.y1 > c.y0 || s > 0.0f)
        {
            AddCircle(c.x, c.y1 + c.round * s, c.z, radius);
        }
    }
    // Four upright lines on the straight part
    const float side = r + outward * c.round;
    for (int i = 0; i < 4 && c.y1 > c.y0; i++)
    {
        const float a = XM_PIDIV2 * i;
        AddLine({ c.x + cosf(a) * side, c.y0, c.z + sinf(a) * side },
            { c.x + cosf(a) * side, c.y1, c.z + sinf(a) * side });
    }
}

void Collision3D_Debug_Add(const Collider& c)
{
    if (!g_Enabled || !DebugMode_IsActive()) { return; }

    switch (c.foot)
    {
    case kFoot_Disc:
        AddRoundedEdge(c, c.radius, 1.0f);
        break;
    case kFoot_Ring:
        AddRoundedEdge(c, c.radius, 1.0f);		// outer edge
        AddRoundedEdge(c, c.inner, -1.0f);		// inner edge
        break;
    case kFoot_Rect:
        Collision3D_Debug_Add(CollisionAABB(c.halfX + c.round, (c.y1 - c.y0) * 0.5f + c.round, c.halfZ + c.round,
            { c.x, (c.y0 + c.y1) * 0.5f, c.z }));
        break;
    }
}

void Collision3D_Debug_Add(const ColliderSet& set)
{
    for (int i = 0; i < set.count; i++)
    {
        Collision3D_Debug_Add(set.part[i]);
    }
}

void Collision3D_Debug_SetEnabled(bool enabled)
{
    g_Enabled = enabled;
}

void Collision3D_Debug_Draw()
{
    RenderState_SetDepth(kDepth_Off);

    if (g_LineCount == 0) { return; }

    D3D11_MAPPED_SUBRESOURCE msr{};
    Direct3D_GetDeviceContext()->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    memcpy(msr.pData, g_LineBuffer, sizeof(XMFLOAT3) * g_LineCount * 2);
    Direct3D_GetDeviceContext()->Unmap(g_pVertexBuffer, 0);

    UINT stride = sizeof(XMFLOAT3);
    UINT offset = 0;
    Direct3D_GetDeviceContext()->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

    Direct3D_GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

    Direct3D_GetDeviceContext()->Draw(g_LineCount * 2, 0);

    g_LineCount = 0;
}
