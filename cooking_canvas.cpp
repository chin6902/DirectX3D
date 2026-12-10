/*============================================================================
Contents   :  [cooking_canvas.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/10
-----------------------------------------------------------------------------

============================================================================*/
#include <cmath>
#include "config.h"
#include "cooking_canvas.h"

static constexpr float PANEL_LEFT = SCREEN_WIDTH - PANEL_W - 24.0f;
static constexpr float PANEL_TOP = SCREEN_HEIGHT - PANEL_H - 170.0f;

static float g_Scale = 1.0f;

void Canvas_ScreenToPanel(int screen_x, int screen_y, float* panel_x, float* panel_y)
{
	*panel_x = screen_x / g_Scale - PANEL_LEFT;
	*panel_y = screen_y / g_Scale - PANEL_TOP;
}

#ifdef _DEBUG
#include "imgui.h"

static ImVec2 P(float x, float y)		
{
	return ImVec2((PANEL_LEFT + x) * g_Scale, (PANEL_TOP + y) * g_Scale);
}

static ImU32 C(CanvasColor c)
{
	return IM_COL32(c.r, c.g, c.b, c.a);
}

static ImDrawList* DL()
{
	return ImGui::GetForegroundDrawList();
}

void Canvas_Begin()
{
	g_Scale = ImGui::GetIO().DisplaySize.x / SCREEN_WIDTH;
}

void Canvas_Panel()
{
	DL()->AddRectFilled(P(0, 0), P(PANEL_W, PANEL_H), IM_COL32(25, 22, 20, 210), 10.0f * g_Scale);
	DL()->AddRect(P(0, 0), P(PANEL_W, PANEL_H), IM_COL32(200, 170, 120, 255), 10.0f * g_Scale, 0, 2.0f);
}

void Canvas_Circle(float x, float y, float radius, CanvasColor color)
{
	DL()->AddCircleFilled(P(x, y), radius * g_Scale, C(color), 32);
}

void Canvas_Ring(float x, float y, float radius, CanvasColor color, float thickness)
{
	DL()->AddCircle(P(x, y), radius * g_Scale, C(color), 32, thickness * g_Scale);
}

void Canvas_Box(float cx, float cy, float w, float h, float angle, CanvasColor color)
{
	const float c = cosf(angle), s = sinf(angle);
	const float hx = w * 0.5f, hy = h * 0.5f;
	ImVec2 p[4];
	const float corner[4][2] = { { -hx, -hy }, { hx, -hy }, { hx, hy }, { -hx, hy } };
	for (int i = 0; i < 4; i++)
	{
		p[i] = P(cx + corner[i][0] * c - corner[i][1] * s, cy + corner[i][0] * s + corner[i][1] * c);
	}
	DL()->AddQuadFilled(p[0], p[1], p[2], p[3], C(color));
}

void Canvas_Line(float x0, float y0, float x1, float y1, CanvasColor color, float thickness)
{
	DL()->AddLine(P(x0, y0), P(x1, y1), C(color), thickness * g_Scale);
}

void Canvas_Text(float x, float y, const char* text, CanvasColor color)
{
	DL()->AddText(P(x, y), C(color), text);
}

void Canvas_Bar(float x, float y, float w, float h, float fill, CanvasColor color)
{
	fill = fill < 0.0f ? 0.0f : (fill > 1.0f ? 1.0f : fill);
	DL()->AddRectFilled(P(x, y), P(x + w, y + h), IM_COL32(60, 60, 60, 255), 3.0f);
	DL()->AddRectFilled(P(x, y), P(x + w * fill, y + h), C(color), 3.0f);
}

#else

void Canvas_Begin() {}
void Canvas_Panel() {}
void Canvas_Circle(float, float, float, CanvasColor) {}
void Canvas_Ring(float, float, float, CanvasColor, float) {}
void Canvas_Box(float, float, float, float, float, CanvasColor) {}
void Canvas_Line(float, float, float, float, CanvasColor, float) {}
void Canvas_Text(float, float, const char*, CanvasColor) {}
void Canvas_Bar(float, float, float, float, float, CanvasColor) {}

#endif
