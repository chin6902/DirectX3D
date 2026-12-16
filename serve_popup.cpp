/*============================================================================
Contents   :  [serve_popup.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#include "serve_popup.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "cooking_canvas.h"
#include "config.h"
#include "camera.h"
#include "camera_manager.h"
#include "game_enemy.h"
#include "enemy_manager.h"
#include "game_battle.h"
#include "game_event.h"

using namespace DirectX;

static constexpr int   MAX_LINES = 8;
static constexpr float STEP = 0.35f;		
static constexpr float HOLD = 1.2f;			
static constexpr float FADE = 0.4f;
static constexpr float LINE_H = 34.0f;

struct PopupLine
{
	char        text[32]{};
	CanvasColor color{};
	float       size{};
};

static PopupLine g_Lines[MAX_LINES];
static int       g_Count = 0;
static float     g_Time = -1.0f;		
static int       g_Listener = -1;

static void Add(const char* text, CanvasColor color, float size)
{
	if (g_Count >= MAX_LINES)
	{
		return;
	}
	PopupLine& line = g_Lines[g_Count++];
	snprintf(line.text, sizeof(line.text), "%s", text);
	line.color = color;
	line.size = size;
}

static void OnServeDone()
{
	const ServeResult& r = Battle_GetLastServe();
	g_Count = 0;

	if (!r.met && !r.partial)
	{
		Add("MISS...", { 180, 180, 180 }, 30.0f);
	}
	else
	{
		if (r.signature)  Add("SIGNATURE!", { 255, 210, 80 }, 28.0f);
		if (r.firstTime)  Add("FIRST TIME!", { 120, 230, 120 }, 28.0f);
		if (r.perfect)    Add("PERFECT COOK!", { 255, 160, 60 }, 28.0f);
		if (r.critical)   Add("CRITICAL!", { 255, 80, 60 }, 34.0f);
		if (r.partial)    Add("ALMOST... x0.5", { 200, 200, 200 }, 26.0f);
		if (!r.cuisineOK) Add("WRONG CUISINE x0.5", { 200, 200, 200 }, 22.0f);

		char damage[16];
		snprintf(damage, sizeof(damage), "%d", (int)(r.damage + 0.5f));
		Add(damage, { 255, 255, 255 }, 52.0f);
	}
	g_Time = 0.0f;
}

void ServePopup_Initialize()
{
	g_Count = 0;
	g_Time = -1.0f;
	g_Listener = GameEvent_Subscribe(kGameEvent_ServeDone, []() { OnServeDone(); });
}

void ServePopup_Finalize()
{
	GameEvent_Unsubscribe(g_Listener);
	g_Listener = -1;
}

void ServePopup_Update(float real_delta_time)
{
	if (g_Time < 0.0f)
	{
		return;
	}
	g_Time += real_delta_time;
	if (g_Time > (g_Count - 1) * STEP + HOLD + FADE)
	{
		g_Time = -1.0f;
	}
}

static bool BossOnScreen(float* x, float* y)
{
	const GameEnemy* boss = EnemyManager_FindFirst(kEnemyType_Boss);
	const Camera* camera = CameraManager_GetActive();
	if (!boss || !camera)
	{
		return false;
	}

	const CollisionAABB aabb = boss->GetAABB();
	const XMFLOAT3 c = aabb.GetCenter();
	const XMVECTOR top = XMVectorSet(c.x, c.y + aabb.GetHalfHeight() + 0.5f, c.z, 1.0f);
	const XMVECTOR clip = XMVector4Transform(top, camera->GetViewMatrix() * camera->GetProjectionMatrix());

	const float w = XMVectorGetW(clip);
	if (w <= 0.0f)
	{
		return false;		// behind the camera
	}
	*x = (XMVectorGetX(clip) / w * 0.5f + 0.5f) * SCREEN_WIDTH;
	*y = (0.5f - XMVectorGetY(clip) / w * 0.5f) * SCREEN_HEIGHT;
	return true;
}

void ServePopup_Draw()
{
	float x, y;
	if (g_Time < 0.0f || !BossOnScreen(&x, &y))
	{
		return;
	}

	const float end = (g_Count - 1) * STEP + HOLD;
	const float alpha = std::clamp((end + FADE - g_Time) / FADE, 0.0f, 1.0f);

	Canvas_Begin(0.0f, 0.0f);
	const float top = y - g_Count * LINE_H;		
	for (int i = 0; i < g_Count; i++)
	{
		const float t = g_Time - i * STEP;
		if (t < 0.0f)
		{
			break;		
		}

		const PopupLine& line = g_Lines[i];
		const float size = line.size * (1.0f + 0.5f * std::max(1.0f - t / 0.15f, 0.0f));
		const float width = strlen(line.text) * size * 0.55f;
		const float ly = top + i * LINE_H;
		Canvas_Text(x - width * 0.5f + 2.0f, ly + 2.0f, line.text, { 0, 0, 0, (unsigned char)(160 * alpha) }, size);	// shadow
		Canvas_Text(x - width * 0.5f, ly, line.text, Fade(line.color, alpha), size);
	}
}
