/*============================================================================
Contents   :  [cooking.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/10
-----------------------------------------------------------------------------

============================================================================*/
#include "input_keyboard.h"
#include "input_mouse.h"

#include <memory>
#include <string>

#include "cooking.h"
#include "cooking_game.h"
#include "cooking_canvas.h"
#include "food_system.h"
#include "AIService.h"
#include "game_battle.h"
#include "kitchen_station.h"
#include "cook_spot.h"
#include "game_player.h"
#include "enemy_manager.h"
#include "game_enemy.h"

static constexpr float GRADE_PERFECT = 0.8f;
static constexpr float GRADE_GOOD = 0.5f;

static bool     g_Active = false;
static int      g_RequestId = -1;
static bool     g_HasFood = false;
static FoodData g_Food;

static std::unique_ptr<CookingGame> g_Game;		

// The mouse, last frame 
static float g_PrevX = 0.0f, g_PrevY = 0.0f;
static bool  g_HasPrev = false;

static void End()
{
	g_Active = false;
	g_RequestId = -1;
	g_Game.reset();
	CookSpot_Remove();
}

static const FoodResult* FindResult(int id)
{
	for (int i = 0; i < FoodSystem_GetResultCount(); i++)
	{
		const FoodResult& r = FoodSystem_GetResult(i);
		if (r.id == id)
		{
			return &r;
		}
	}

	return nullptr;
}

static void PutOnRack(const FoodData& food, CookQuality quality)
{
	std::string message;
	if (Battle_AddDish(food, quality))
	{
		message = food.name + ": " + CookQualityName(quality) + "!";
	}
	else
	{
		message = "The plate rack is full!" + food.name + "was thrown away.";
	}

	Battle_SetMessage(message.c_str());
	End();
}

static void OnFood(const FoodData& food)
{
	if (!food.isFood)
	{
		const std::string message = food.name + ": " + RefusalReason(food);
		Battle_SetMessage(message.c_str());
		End();
		return;
	}
	if (food.kind == "ingredient")
	{
		PutOnRack(food, kCook_Good);
		return;
	}
	g_Food = food;
	g_HasFood = true;
}

static CookQuality Grade(float total)
{
	if (total >= GRADE_PERFECT) return kCook_Perfect;
	if (total >= GRADE_GOOD)    return kCook_Good;
	return kCook_Burnt;
}

static CookingInput ReadInput(float dt)
{
	CookingInput in;
	KitchenStation_ScreenToWork(InputMouse_GetX(), InputMouse_GetY(), &in.x, &in.y);
	if (g_HasPrev && dt > 0.0f)
	{
		in.vx = (in.x - g_PrevX) / dt;
		in.vy = (in.y - g_PrevY) / dt;
	}
	g_PrevX = in.x;
	g_PrevY = in.y;
	g_HasPrev = true;

	in.down = InputMouse_IsPress(MOUSE_BUTTON_LEFT);
	in.pressed = InputMouse_IsTrigger(MOUSE_BUTTON_LEFT);
	in.released = InputMouse_IsRelease(MOUSE_BUTTON_LEFT);
	return in;
}


void Cooking_Initialize()
{
	End();
}

void Cooking_Finalize()
{
	End();
}

void Cooking_Start(int request_id)
{
	g_Active = true;
	g_RequestId = request_id;
	g_HasFood = false;
	g_HasPrev = false;
	g_Game.reset();

	const GameEnemy* boss = EnemyManager_FindFirst(kEnemyType_Boss);
	const DirectX::XMFLOAT3 bossPos = boss ? boss->GetPosition() : DirectX::XMFLOAT3{ 0.0f, 0.0f, 0.0f };
	CookSpot_Spawn(GamePlayer_GetPosition(), bossPos);
}

void Cooking_Cancel()
{
	if (g_Active)
	{
		Battle_SetMessage("Cooking cancelled");
	}

	End();
}

void Cooking_Update(float real_delta_time)
{
	if (!g_Active) return;

	if (InputKeyboard_IsTrigger(KK_BACK))
	{
		Cooking_Cancel();
		return;
	}

	if (!g_HasFood)
	{
		if (const FoodResult* r = FindResult(g_RequestId))
		{
			OnFood(r->food);
			if (!g_Active)
			{
				return;
			}
		}
	}

	if (!g_Game)
	{
		if (g_HasFood && CookSpot_IsPlayerInside())
		{
			g_Game = CookingGame_CreateFor(g_Food);
			g_HasPrev = false;
		}
		return;
	}

	// if (!CookSpot_IsPlayerInside()) return;

	g_Game->Update(real_delta_time, ReadInput(real_delta_time));

	if (g_Game->IsDone())
	{
		PutOnRack(g_Food, Grade(g_Game->GetScore()));
	}
}

static void DrawCounter()
{
	const float WALL = 140.0f;	
	Canvas_Box(PANEL_W * 0.5f, WALL * 0.5f, PANEL_W, WALL, 0.0f, { 58, 62, 72 });
	for (float y = 35.0f; y < WALL; y += 35.0f)
	{
		Canvas_Line(0.0f, y, PANEL_W, y, { 48, 52, 60 }, 2.0f);
	}
	for (float x = 50.0f; x < PANEL_W; x += 50.0f)
	{
		Canvas_Line(x, 0.0f, x, WALL, { 48, 52, 60 }, 2.0f);
	}

	Canvas_Box(PANEL_W * 0.5f, (WALL + PANEL_H) * 0.5f, PANEL_W, PANEL_H - WALL, 0.0f, { 150, 110, 75 });
	// Plank lines that spread out towards us: the counter looks flat and deep.
	// A line that would leave the panel is cut where it meets the side.
	for (float x = 40.0f; x < PANEL_W; x += 40.0f)
	{
		float frontX = PANEL_W * 0.5f + (x - PANEL_W * 0.5f) * 1.6f;
		float frontY = PANEL_H;
		if (frontX < 0.0f || frontX > PANEL_W)
		{
			const float side = (frontX < 0.0f) ? 0.0f : PANEL_W;
			frontY = WALL + (PANEL_H - WALL) * (side - x) / (frontX - x);
			frontX = side;
		}
		Canvas_Line(x, WALL, frontX, frontY, { 135, 98, 66 }, 2.0f);
	}
	Canvas_Line(0.0f, WALL, PANEL_W, WALL, { 185, 145, 105 }, 3.0f);	// the counter's back edge
}

void Cooking_DrawUI()
{
	if (!g_Game)
	{
		return;
	}
	DrawCounter();

	char title[160];
	snprintf(title, sizeof(title), "%s: %s (%s)", g_Game->GetName(), g_Food.name.c_str(), g_Food.cookMethod.c_str());
	Canvas_Text(16.0f, 12.0f, title, { 255, 230, 160 });
	Canvas_Text(16.0f, 32.0f, g_Game->GetHint(), { 200, 200, 200 });

	g_Game->Draw();

	Canvas_Text(16.0f, PANEL_H + 10.0f, "[Backspace] cancel", { 150, 150, 150 });
}

bool Cooking_IsCooking()
{
	return g_Active && g_Game != nullptr;
}

bool Cooking_IsWaitingForAI()
{
	return g_Active && !g_HasFood;
}

const char* Cooking_GetDishName()
{
	return g_HasFood ? g_Food.name.c_str() : "";
}

bool Cooking_IsActive()
{
	return g_Active;
}
