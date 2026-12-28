/*============================================================================
Contents   :  [kitchen_station.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/15
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cstdio>

#include "config.h"
#include "kitchen_station.h"
#include "cooking_canvas.h"
#include "cooking.h"
#include "food_ui.h"
#include "player_mode.h"
#include "game_battle.h"
#include "BattleRules.h"
#include "basket.h"
#include "plate_rack.h"
#include "ingredient_drop.h"
#include "dish_picture.h"

// --- Layout
static constexpr float STATION_W = 480.0f;
static constexpr float MARGIN = 16.0f;
static constexpr float LEFT = SCREEN_WIDTH - MARGIN - STATION_W;
static constexpr float TICKET_H = 170.0f;
static constexpr float WORK_Y = TICKET_H + 12.0f;
static constexpr float WORK_H = PANEL_H + 48.0f;
static constexpr float INPUT_H = 250.0f;
static constexpr float RESULT_H = 330.0f;
static constexpr float GAME_X = (STATION_W - PANEL_W) * 0.5f;
static constexpr float GAME_Y = 8.0f;

static constexpr float SLIDE_SECONDS = 0.15f;
static constexpr float RESULT_SECONDS = 3.0f;
static constexpr float NOTE_SECONDS = 2.0f;
static constexpr float NOTE_H = 56.0f;

static const CanvasColor kPaper = { 250, 243, 225, 240 };
static const CanvasColor kInk = { 45, 35, 30 };
static const CanvasColor kInkLight = { 120, 105, 90 };
static const CanvasColor kCard = { 28, 24, 22, 225 };
static const CanvasColor kBrass = { 200, 170, 120 };
static const CanvasColor kRed = { 210, 60, 45 };

static const CanvasColor kTasteColor[TASTE_COUNT] =
{
	{ 235, 120, 170 },		// sweet: pink
	{ 120, 160, 210 },		// salty: blue
	{ 220, 195, 50 },		// sour: yellow
	{ 220, 75, 55 },		// spicy: red
};

enum WorkContent
{
	kWork_Input,		// Focus: the text box
	kWork_Cooking,		// the minigames
	kWork_Result,		// a moment after cooking, before it slides out
};

static bool        g_Visible = false;
static float       g_Slide = 0.0f;
static float       g_ResultTimer = 0.0f;
static WorkContent g_Content = kWork_Input;
static InputMode   g_PrevMode = kInput_Explore;
static bool		   g_WasPlating = false;
static bool        g_WasWaiting = false;
static float       g_NoteTimer = 0.0f;

// Starts slow, ends slow.
static float Ease(float t)
{
	return t * t * (3.0f - 2.0f * t);
}

static float WorkLeft()
{
	return LEFT + (1.0f - Ease(g_Slide)) * (STATION_W + MARGIN + 8.0f);
}

void KitchenStation_Initialize()
{
	g_Visible = true;
	g_Slide = 0.0f;
	g_ResultTimer = 0.0f;
	g_Content = kWork_Input;
	g_PrevMode = kInput_Explore;
	g_WasPlating = false;
	g_WasWaiting = false;
	g_NoteTimer = 0.0f;
}

void KitchenStation_Finalize()
{
	g_Visible = false;
}

void KitchenStation_Update(float real_delta_time)
{
	const InputMode mode = PlayerMode_Get();
	const bool plating = Cooking_IsPlating();

	if (mode == kInput_Focus)
	{
		g_Content = kWork_Input;
		g_ResultTimer = 0.0f;
	}
	else if (mode == kInput_Cooking)
	{
		g_Content = kWork_Cooking;
	}
	else if (!plating && (g_WasPlating || g_PrevMode == kInput_Cooking))
	{
		g_Content = kWork_Result;		
		g_ResultTimer = RESULT_SECONDS;
	}
	g_PrevMode = mode;
	g_WasPlating = plating;

	// The dish ended before cooking (refused, cancelled): show the message for a moment.
	const bool waiting = Cooking_IsActive() && !Cooking_IsCooking();
	if (g_WasWaiting && !waiting && !Cooking_IsCooking() && g_ResultTimer <= 0.0f)
	{
		g_NoteTimer = NOTE_SECONDS;
	}
	g_WasWaiting = waiting;
	g_NoteTimer -= real_delta_time;

	g_ResultTimer -= real_delta_time;
	const bool open = mode == kInput_Focus || mode == kInput_Cooking || g_ResultTimer > 0.0f;

	const float step = real_delta_time / SLIDE_SECONDS;
	g_Slide = std::clamp(g_Slide + (open ? step : -step), 0.0f, 1.0f);
}

float KitchenStation_GetCameraShift()
{
	// Half of what the station covers: the world is centred in what is left.
	return Ease(g_Slide) * (STATION_W + MARGIN) * 0.5f;
}

void KitchenStation_ScreenToWork(int screen_x, int screen_y, float* x, float* y)
{
	Canvas_ScreenToPanel(screen_x, screen_y, WorkLeft() + GAME_X, MARGIN + WORK_Y + GAME_Y, x, y);
}

// --- Drawing ---

static void DrawGauge(float y)
{
	const float gauge = PlayerMode_GetFocusGauge();
	const bool  focus = (PlayerMode_Get() == kInput_Focus);

	const CanvasColor color = focus ? CanvasColor{ 70, 130, 230 }
		: PlayerMode_CanFocus() ? CanvasColor{ 120, 120, 180 }
	: CanvasColor{ 150, 150, 150 };

	Canvas_Text(16.0f, y, "FOCUS", kInk);
	Canvas_Bar(84.0f, y, STATION_W - 100.0f, 20.0f, gauge, color);
	if (PlayerMode_Get() == kInput_Explore && PlayerMode_CanFocus())
	{
		Canvas_Text(92.0f, y + 2.0f, "[Enter] type an ingredient", { 255, 255, 255 }, 15.0f);		// on the bar
	}
}

static void DrawTicket()
{
	Canvas_Panel(STATION_W, TICKET_H, kPaper, kBrass);

	const Order& order = Battle_GetOrder();
	char text[96];

	snprintf(text, sizeof(text), "ORDER %d", Battle_GetOrderNumber());
	Canvas_Text(16.0f, 10.0f, text, kInk, 26.0f);

	const float time = Battle_GetOrderTimeLeft();
	snprintf(text, sizeof(text), "%.0f s", time);
	Canvas_Text(STATION_W - 80.0f, 10.0f, text, time < 10.0f ? kRed : kInk, 26.0f);

	// One tag per taste: known and needed = its colour, hidden = ???, known but not needed = crossed out
	const CanvasColor kHidden = { 150, 140, 125 };
	float x = 16.0f;
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (order.need.value[k] == 0 || !Battle_IsTasteKnown(k))
		{
			continue;
		}
		Canvas_Box(x + 52.0f, 62.0f, 104.0f, 26.0f, 0.0f, kTasteColor[k]);
		snprintf(text, sizeof(text), "%s %d%s", TasteName(k), order.need.value[k], Battle_IsTasteNew(k) ? " NEW" : "");
		Canvas_Text(x + 8.0f, 52.0f, text, { 255, 255, 255 });
		x += 114.0f;
	}
	bool anyHidden = false;
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (order.need.value[k] == 0 || Battle_IsTasteKnown(k))
		{
			continue;
		}
		anyHidden = true;
		Canvas_Box(x + 52.0f, 62.0f, 104.0f, 26.0f, 0.0f, kHidden);
		Canvas_Text(x + 38.0f, 52.0f, "???", { 255, 255, 255 });
		x += 114.0f;
	}
	x = 16.0f;
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (order.need.value[k] == 0 && Battle_IsTasteKnown(k))
		{
			Canvas_Text(x, 80.0f, TasteName(k), kInkLight, 16.0f);
			Canvas_Line(x - 2.0f, 90.0f, x + 42.0f, 90.0f, kRed, 2.0f);
			x += 60.0f;
		}
	}

	// The time, with a mark where the next hidden taste shows
	Canvas_Bar(16.0f, 108.0f, STATION_W - 32.0f, 10.0f, time / Battle_GetOrderSeconds(), time < 10.0f ? kRed : kInkLight);
	if (anyHidden)
	{
		for (float mark : { 0.6f, 0.3f })
		{
			const float mx = 16.0f + (STATION_W - 32.0f) * mark;
			Canvas_Line(mx, 104.0f, mx, 122.0f, kInk, 2.0f);
		}
	}

	DrawGauge(TICKET_H - 36.0f);
}

static void DrawInputCard(float left, float top)
{
	Canvas_Text(24.0f, 20.0f, "Which ingredient?", { 255, 230, 160 }, 28.0f);
	Canvas_Text(24.0f, 60.0f, "Real or mythical (Japanese is fine too)", { 190, 180, 165 });

	// The text box is an ImGui window, placed in window pixels.
	const float scale = Canvas_GetScale();
	FoodUI_DrawInput((left + 16.0f) * scale, (top + 92.0f) * scale, (STATION_W - 32.0f) * scale);

	Canvas_Text(24.0f, INPUT_H - 60.0f, "[Enter] put it in the basket", { 190, 180, 165 });
	Canvas_Text(24.0f, INPUT_H - 34.0f, "[Esc] back to the fight", { 190, 180, 165 });
}

static void DrawResultCard()
{
	const FoodData* dish = Cooking_GetFinished();
	if (!dish)
	{
		Canvas_Text(24.0f, 20.0f, Battle_GetMessage(), { 255, 230, 160 }, 24.0f, STATION_W - 48.0f);
		return;
	}

	DishPicture_DrawCanvas(*dish, STATION_W * 0.5f, 96.0f, 190.0f);
	Canvas_Text(24.0f, 166.0f, dish->name.c_str(), { 255, 230, 160 }, 28.0f);
	Canvas_Text(24.0f, 200.0f, dish->nameJa.c_str(), { 200, 190, 175 }, 18.0f);
	Canvas_Text(24.0f, 226.0f, dish->description.c_str(), { 245, 245, 245 }, 16.0f, STATION_W - 48.0f);

	const Taste taste = TasteOf(*dish);
	char text[32];
	float x = 24.0f;
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (taste.value[k] > 0)
		{
			Canvas_Box(x + 48.0f, 281.0f, 96.0f, 24.0f, 0.0f, kTasteColor[k]);
			snprintf(text, sizeof(text), "%s %d", TasteName(k), taste.value[k]);
			Canvas_Text(x + 8.0f, 272.0f, text, { 255, 255, 255 });
			x += 106.0f;
		}
	}
	Canvas_Text(24.0f, 300.0f, Battle_GetMessage(), { 200, 190, 175 }, 17.0f, STATION_W - 48.0f);
}

// Under the ticket, while the work card is folded: what is cooking, or how it ended.
static void DrawNote()
{
	const bool waiting = Cooking_IsActive() && !Cooking_IsCooking();
	if (g_Slide > 0.0f || (!waiting && g_NoteTimer <= 0.0f))
	{
		return;
	}

	Canvas_Begin(LEFT, MARGIN + WORK_Y);
	Canvas_Panel(STATION_W, NOTE_H, kCard, kBrass);
	if (waiting)
	{
		Canvas_Text(16.0f, 6.0f, Cooking_IsPlating() ? "Plating your dish..." : "The chef is thinking...", { 255, 230, 160 }, 22.0f);
		Canvas_Text(16.0f, 33.0f, Cooking_GetIngredientNames(), { 190, 180, 165 }, 15.0f);
	}
	else
	{
		Canvas_Text(16.0f, 16.0f, Battle_GetMessage(), { 245, 245, 245 }, 17.0f, STATION_W - 32.0f);
	}
	Canvas_Begin(LEFT, MARGIN);
}

void KitchenStation_Draw()
{
	if (!g_Visible)
	{
		return;
	}

	IngredientDrop_DrawLabels();
	Basket_DrawText();
	PlateRack_DrawText();

	Canvas_Begin(LEFT, MARGIN);
	DrawTicket();
	DrawNote();

	if (g_Slide <= 0.0f)
	{
		return;		// folded: only the ticket
	}

	const float left = WorkLeft();
	const float top = MARGIN + WORK_Y;
	Canvas_Begin(left, top);
	const float height = (g_Content == kWork_Cooking) ? WORK_H : (g_Content == kWork_Result) ? RESULT_H : INPUT_H;
	Canvas_Panel(STATION_W, height, kCard, kBrass);

	switch (g_Content)
	{
	case kWork_Input:
		DrawInputCard(left, top);
		break;
	case kWork_Cooking:
		Canvas_Begin(left + GAME_X, top + GAME_Y);
		Cooking_DrawUI();
		break;
	case kWork_Result:
		DrawResultCard();
		break;
	}
}