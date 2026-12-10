/*============================================================================
Contents   :  [cooking_canvas.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/10
-----------------------------------------------------------------------------

============================================================================*/
#ifndef COOKING_CANVAS_H
#define COOKING_CANVAS_H

constexpr float PANEL_W = 400.0f;
constexpr float PANEL_H = 400.0f;

struct CanvasColor
{
    unsigned char r, g, b, a = 255;
};

void Canvas_Begin();

void Canvas_Panel();		
void Canvas_Circle(float x, float y, float radius, CanvasColor color);
void Canvas_Ring(float x, float y, float radius, CanvasColor color, float thickness);
void Canvas_Box(float cx, float cy, float w, float h, float angle, CanvasColor color);	
void Canvas_Line(float x0, float y0, float x1, float y1, CanvasColor color, float thickness);
void Canvas_Text(float x, float y, const char* text, CanvasColor color);
void Canvas_Bar(float x, float y, float w, float h, float fill, CanvasColor color);

void Canvas_ScreenToPanel(int screen_x, int screen_y, float* panel_x, float* panel_y);

#endif
