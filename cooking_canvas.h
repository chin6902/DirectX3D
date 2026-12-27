/*============================================================================
Contents   :  [cooking_canvas.h]

Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#ifndef COOKING_CANVAS_H
#define COOKING_CANVAS_H

constexpr float PANEL_W = 400.0f;		
constexpr float PANEL_H = 400.0f;

constexpr float SQUASH = 0.42f;

struct CanvasColor
{
    unsigned char r{};
    unsigned char g{};
    unsigned char b{};
    unsigned char a = 255;
};

CanvasColor Shade(CanvasColor color, float amount);	
CanvasColor Fade(CanvasColor color, float alpha);	

void  Canvas_Begin(float left, float top);			
float Canvas_GetScale();							
void  Canvas_ScreenToPanel(int screen_x, int screen_y, float left, float top, float* panel_x, float* panel_y);

void Canvas_Panel(float w, float h, CanvasColor fill, CanvasColor border);
void Canvas_Circle(float x, float y, float radius, CanvasColor color);
void Canvas_Ring(float x, float y, float radius, CanvasColor color, float thickness);
void Canvas_Box(float cx, float cy, float w, float h, float angle, CanvasColor color);
void Canvas_Quad(const float xy[8], CanvasColor color);		
void Canvas_Line(float x0, float y0, float x1, float y1, CanvasColor color, float thickness);
void Canvas_Text(float x, float y, const char* text, CanvasColor color, float size = 0.0f, float wrap = 0.0f);	
void Canvas_Bar(float x, float y, float w, float h, float fill, CanvasColor color);

void Canvas_Ellipse(float x, float y, float rx, float ry, CanvasColor color, float angle = 0.0f);
void Canvas_EllipseRing(float x, float y, float rx, float ry, CanvasColor color, float thickness);
void Canvas_HalfEllipse(float x, float y, float rx, float ry, CanvasColor color);	
void Canvas_Shadow(float x, float ground_y, float rx, float height);				
void Canvas_Cylinder(float x, float top_y, float rx, float depth, CanvasColor side, CanvasColor top);
void Canvas_Bowl(float x, float rim_y, float rx, float depth, CanvasColor outside, CanvasColor inside);
void Canvas_Slab(float cx, float top_y, float w, float h, float depth, CanvasColor top);	

void Canvas_Image(int texture_id, float cx, float cy, float w, float h, float u, float v, float uw, float vh, CanvasColor tint);

#endif
