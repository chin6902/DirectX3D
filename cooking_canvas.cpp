/*============================================================================
Contents   :  [cooking_canvas.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include "config.h"
#include "cooking_canvas.h"

static float g_Left = 0.0f, g_Top = 0.0f;
static float g_Scale = 1.0f;

CanvasColor Shade(CanvasColor color, float amount)
{
	auto channel = [amount](unsigned char c)
		{
			return (unsigned char)std::clamp(c * amount, 0.0f, 255.0f);
		};
	return { channel(color.r), channel(color.g), channel(color.b), color.a };
}

CanvasColor Fade(CanvasColor color, float alpha)
{
	color.a = (unsigned char)(std::clamp(alpha, 0.0f, 1.0f) * color.a);
	return color;
}

float Canvas_GetScale()
{
	return g_Scale;
}

void Canvas_ScreenToPanel(int screen_x, int screen_y, float left, float top, float* panel_x, float* panel_y)
{
	*panel_x = screen_x / g_Scale - left;
	*panel_y = screen_y / g_Scale - top;
}

void Canvas_Shadow(float x, float ground_y, float rx, float height)
{
	const float h = std::max(height, 0.0f);
	const float size = std::max(1.0f - h / 600.0f, 0.4f);	// higher: smaller
	const float alpha = std::max(1.0f - h / 400.0f, 0.25f);	// higher: lighter
	Canvas_Ellipse(x, ground_y, rx * size, rx * size * SQUASH, { 0, 0, 0, (unsigned char)(90 * alpha) });
}

void Canvas_Cylinder(float x, float top_y, float rx, float depth, CanvasColor side, CanvasColor top)
{
	const float ry = rx * SQUASH;
	Canvas_HalfEllipse(x, top_y + depth, rx, ry, side);
	Canvas_Box(x, top_y + depth * 0.5f, rx * 2.0f, depth, 0.0f, side);		// the side
	Canvas_Ellipse(x, top_y, rx, ry, top);									// the top
}

void Canvas_Bowl(float x, float rim_y, float rx, float depth, CanvasColor outside, CanvasColor inside)
{
	Canvas_HalfEllipse(x, rim_y, rx, depth, outside);							// the round body
	Canvas_Ellipse(x, rim_y, rx, rx * SQUASH, Shade(outside, 1.25f));			// the rim
	Canvas_Ellipse(x, rim_y + 2.0f, rx * 0.88f, rx * 0.88f * SQUASH, inside);	// looking in
}

void Canvas_Slab(float cx, float top_y, float w, float h, float depth, CanvasColor top)
{
	const float back = w * 0.46f, front = w * 0.5f;
	const float face[8] = { cx - back, top_y, cx + back, top_y, cx + front, top_y + h, cx - front, top_y + h };
	Canvas_Quad(face, top);
	Canvas_Box(cx, top_y + h + depth * 0.5f, w, depth, 0.0f, Shade(top, 0.7f));	// the front side
}

#ifdef _DEBUG
#include "imgui.h"
#include "texture.h"

static ImVec2 P(float x, float y)
{
	return ImVec2((g_Left + x) * g_Scale, (g_Top + y) * g_Scale);
}

static ImU32 C(CanvasColor c)
{
	return IM_COL32(c.r, c.g, c.b, c.a);
}

// Behind every ImGui window, so the text box (a window) can sit on the station.
static ImDrawList* DL()
{
	return ImGui::GetBackgroundDrawList();
}

void Canvas_Begin(float left, float top)
{
	g_Left = left;
	g_Top = top;
	g_Scale = ImGui::GetIO().DisplaySize.x / SCREEN_WIDTH;
}

void Canvas_Panel(float w, float h, CanvasColor fill, CanvasColor border)
{
	DL()->AddRectFilled(P(0, 0), P(w, h), C(fill), 12.0f * g_Scale);
	DL()->AddRect(P(0, 0), P(w, h), C(border), 12.0f * g_Scale, 0, 2.0f * g_Scale);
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
	const float corner[4][2] = { { -hx, -hy },{ hx, -hy },{ hx, hy },{ -hx, hy } };
	for (int i = 0; i < 4; i++)
	{
		p[i] = P(cx + corner[i][0] * c - corner[i][1] * s, cy + corner[i][0] * s + corner[i][1] * c);
	}
	DL()->AddQuadFilled(p[0], p[1], p[2], p[3], C(color));
}

void Canvas_Quad(const float xy[8], CanvasColor color)
{
	DL()->AddQuadFilled(P(xy[0], xy[1]), P(xy[2], xy[3]), P(xy[4], xy[5]), P(xy[6], xy[7]), C(color));
}

void Canvas_Line(float x0, float y0, float x1, float y1, CanvasColor color, float thickness)
{
	DL()->AddLine(P(x0, y0), P(x1, y1), C(color), thickness * g_Scale);
}

void Canvas_Text(float x, float y, const char* text, CanvasColor color, float size, float wrap)
{
	// nullptr: the current font. A size of 0 keeps the normal size.
	DL()->AddText(nullptr, size * g_Scale, P(x, y), C(color), text, nullptr, wrap * g_Scale);
}

void Canvas_Bar(float x, float y, float w, float h, float fill, CanvasColor color)
{
	fill = std::clamp(fill, 0.0f, 1.0f);
	DL()->AddRectFilled(P(x, y), P(x + w, y + h), IM_COL32(60, 60, 60, 255), 3.0f * g_Scale);
	DL()->AddRectFilled(P(x, y), P(x + w * fill, y + h), C(color), 3.0f * g_Scale);
}

void Canvas_Image(int texture_id, float cx, float cy, float w, float h, float u, float v, float uw, float vh, CanvasColor tint)
{
	if (!Texture_IsValid(texture_id))
	{
		return;
	}
	const ImTextureID image = (ImTextureID)(intptr_t)Texture_GetSRV(texture_id);
	DL()->AddImage(image, P(cx - w * 0.5f, cy - h * 0.5f), P(cx + w * 0.5f, cy + h * 0.5f), ImVec2(u, v), ImVec2(u + uw, v + vh), C(tint));
}

void Canvas_Ellipse(float x, float y, float rx, float ry, CanvasColor color, float angle)
{
	DL()->AddEllipseFilled(P(x, y), ImVec2(rx * g_Scale, ry * g_Scale), C(color), angle, 32);
}

void Canvas_EllipseRing(float x, float y, float rx, float ry, CanvasColor color, float thickness)
{
	DL()->AddEllipse(P(x, y), ImVec2(rx * g_Scale, ry * g_Scale), C(color), 0.0f, 32, thickness * g_Scale);
}

void Canvas_HalfEllipse(float x, float y, float rx, float ry, CanvasColor color)
{
	// From the right (angle 0) down round to the left (PI): y grows downwards on screen.
	DL()->PathEllipticalArcTo(P(x, y), ImVec2(rx * g_Scale, ry * g_Scale), 0.0f, 0.0f, 3.14159265f, 24);
	DL()->PathFillConvex(C(color));
}

#else

void Canvas_Begin(float left, float top) { g_Left = left; g_Top = top; }
void Canvas_Panel(float, float, CanvasColor, CanvasColor) {}
void Canvas_Circle(float, float, float, CanvasColor) {}
void Canvas_Ring(float, float, float, CanvasColor, float) {}
void Canvas_Box(float, float, float, float, float, CanvasColor) {}
void Canvas_Quad(const float*, CanvasColor) {}
void Canvas_Line(float, float, float, float, CanvasColor, float) {}
void Canvas_Text(float, float, const char*, CanvasColor, float, float) {}
void Canvas_Bar(float, float, float, float, float, CanvasColor) {}
void Canvas_Image(int, float, float, float, float, float, float, float, float, CanvasColor) {}
void Canvas_Ellipse(float, float, float, float, CanvasColor, float) {}
void Canvas_EllipseRing(float, float, float, float, CanvasColor, float) {}
void Canvas_HalfEllipse(float, float, float, float, CanvasColor) {}

#endif
