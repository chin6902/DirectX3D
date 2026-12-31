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
#include "game_audio.h"

using namespace DirectX;

static constexpr int   MAX_LINES = 8;
static constexpr float STEP = 0.35f;
static constexpr float HOLD = 1.2f;
static constexpr float FADE = 0.4f;
static constexpr float LINE_H = 56.0f;
static constexpr bool  SHOW_BANNER = false;		// REST / CHANCE TIME: the boss shows it by itself now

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

// One word per serve
enum WordKind
{
	kWord_Miss,
	kWord_Normal,
	kWord_Good,
	kWord_Perfect,
	kWord_Max,
};
struct WordRow
{
	const char* text;
	CanvasColor color;
	float       size;
};
static const WordRow kWords[kWord_Max] =
{
	{ "MISS",{ 170, 175, 185 }, 44.0f },
	{ "NORMAL",{ 235, 235, 235 }, 44.0f },
	{ "GOOD!",{ 120, 230, 120 }, 54.0f },
	{ "PERFECT!",{ 255, 205,  60 }, 66.0f },
};

struct BannerRow
{
	const char* text;
	CanvasColor color;
	float       size;
	float       time;
};

static const BannerRow kBanners[kOpening_Max] =
{
	{ "",{ 0,   0,   0, 0 },  0.0f, 0.0f },
	{ "REST",{ 120, 200, 255, 255 }, 52.0f, 1.2f },
	{ "CHANCE TIME!",{ 255, 210,  60, 255 }, 92.0f, 1.8f },
};

static int   g_BannerKind = kOpening_None;
static float g_BannerTime = -1.0f;
static int   g_OpeningListener = -1;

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

static WordKind WordOf(const ServeResult& r)
{
	if (r.met)
	{
		return r.perfect ? kWord_Perfect : kWord_Good;
	}
	return r.partial ? kWord_Normal : kWord_Miss;		// partial: almost enough, half the damage
}

static void OnServeDone()
{
	const ServeResult& r = Battle_GetLastServe();
	const WordKind kind = WordOf(r);
	const WordRow& word = kWords[kind];
	g_Count = 0;
	g_Time = 0.0f;
	Add(word.text, word.color, word.size);

	if (kind == kWord_Miss)
	{
		GameAudio_Play(SND_SERVE_MISS);
		return;
	}
	GameAudio_PlayPitched(SND_SERVE_MET, (kind == kWord_Normal) ? 0.8f : 1.0f);
	char damage[16];
	snprintf(damage, sizeof(damage), "%d", (int)(r.damage + 0.5f));
	Add(damage, { 255, 255, 255 }, 52.0f);
}

// 0 -> 1.25 -> 1: jumps out, then settles
static float PopScale(float t)
{
	const float u = std::min(t / 0.3f, 1.0f) - 1.0f;
	return 1.0f + 2.7f * u * u * u + 1.7f * u * u;
}

void ServePopup_Initialize()
{
	g_Count = 0;
	g_Time = -1.0f;
	g_Listener = GameEvent_Subscribe(kGameEvent_ServeDone, []() { OnServeDone(); });

	g_BannerTime = -1.0f;
	g_OpeningListener = GameEvent_Subscribe(kGameEvent_OpeningStarted, []()
		{
			g_BannerKind = Battle_GetOpening();
			g_BannerTime = 0.0f;
			GameAudio_PlayPitched(SND_OPENING, (g_BannerKind == kOpening_Chance) ? 1.0f : 0.75f);
		});
}

void ServePopup_Finalize()
{
	GameEvent_Unsubscribe(g_Listener);
	GameEvent_Unsubscribe(g_OpeningListener);
	g_Listener = -1;
	g_OpeningListener = -1;
}

void ServePopup_Update(float real_delta_time)
{
	if (g_BannerTime >= 0.0f)
	{
		g_BannerTime += real_delta_time;
		if (g_BannerTime > kBanners[g_BannerKind].time)
		{
			g_BannerTime = -1.0f;
		}
	}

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

static void DrawBanner()
{
	if (!SHOW_BANNER || g_BannerTime < 0.0f)
	{
		return;
	}
	const BannerRow& b = kBanners[g_BannerKind];
	const float alpha = std::clamp((b.time - g_BannerTime) / FADE, 0.0f, 1.0f);
	const float size = b.size * (1.0f + 0.4f * std::max(1.0f - g_BannerTime / 0.2f, 0.0f));
	const float width = strlen(b.text) * size * 0.55f;
	const float x = SCREEN_WIDTH * 0.5f - width * 0.5f;
	const float y = SCREEN_HEIGHT * 0.25f - size * 0.5f;

	Canvas_Begin(0.0f, 0.0f);
	Canvas_Text(x + 3.0f, y + 3.0f, b.text, { 0, 0, 0, (unsigned char)(170 * alpha) }, size);
	Canvas_Text(x, y, b.text, Fade(b.color, alpha), size);
}

void ServePopup_Draw()
{
	DrawBanner();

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
		const float size = line.size * PopScale(t);
		const float width = strlen(line.text) * size * 0.55f;
		const float ly = top + i * LINE_H;
		Canvas_Text(x - width * 0.5f + 2.0f, ly + 2.0f, line.text, { 0, 0, 0, (unsigned char)(160 * alpha) }, size);	// shadow
		Canvas_Text(x - width * 0.5f, ly, line.text, Fade(line.color, alpha), size);
	}
}
