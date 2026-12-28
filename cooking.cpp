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
#include "game_audio.h"
#include "kitchen_station.h"
#include "DishMaker.h"
#include "dish_picture.h"

static constexpr float GRADE_PERFECT = 0.8f;
static constexpr float GRADE_GOOD = 0.5f;
static constexpr float PLATE_SECONDS = 15.0f;		// the longest wait for the AI's picture

static bool     g_Active = false;
static int      g_RequestId = -1;
static bool     g_HasFood = false;
static FoodData g_Food;
static std::vector<Ingredient> g_Items;		// what went in
static std::string g_Names;
static bool     g_Finished = false;

static std::unique_ptr<CookingGame> g_Game;

// Plating: the minigame is over, the dish waits for its picture
static bool        g_Plating = false;
static float       g_PlateTime = 0.0f;
static CookQuality g_Quality = kCook_Good;

// The mouse, last frame 
static float g_PrevX = 0.0f, g_PrevY = 0.0f;
static bool  g_HasPrev = false;

//static const SoundId kDishSound[] = { SND_DISH_BAD, SND_DISH_GOOD, SND_DISH_PERFECT };		// CookQuality

static void End()
{
	g_Active = false;
	g_RequestId = -1;
	g_Game.reset();
	g_Plating = false;
}

static void PutOnRack(const FoodData& food, CookQuality quality)
{
	g_Finished = true;
	std::string message;
	if (Battle_AddDish(food, quality))
	{
		message = food.name + ": " + CookQualityName(quality) + "!";
	}
	else
	{
		message = "The dish rack is full! " + food.name + " was thrown away.";
	}

	//GameAudio_Play(kDishSound[quality]);
	Battle_SetMessage(message.c_str());
	End();
}

static void OnFood(const FoodData& food)
{
	if (food.bad)
	{
		// Can't be eaten: no minigame, it lands on the rack as it is
		Battle_AddDish(food, kCook_Bad);
		//GameAudio_Play(SND_DISH_BAD);
		const std::string message = food.name + "! " + food.reason;
		Battle_SetMessage(message.c_str());
		End();
		return;
	}
	g_Food = food;
	g_HasFood = true;
	DishPicture_Request(food, g_Items);		// the AI paints while the player cooks
}

static CookQuality Grade(float total)
{
	if (total >= GRADE_PERFECT) return kCook_Perfect;
	if (total >= GRADE_GOOD)    return kCook_Good;
	return kCook_Bad;
}

static void StartPlating(CookQuality quality)
{
	g_Quality = quality;
	g_Plating = true;
	g_PlateTime = 0.0f;
	g_Game.reset();		// the player can walk again
}

static void UpdatePlating(float real_delta_time)
{
	g_PlateTime += real_delta_time;
	if (DishPicture_IsPainting(g_Food) && g_PlateTime < PLATE_SECONDS)
	{
		return;
	}

	// Too slow, failed or offline: this dish keeps our own picture, even if the AI's comes later
	if (!DishPicture_HasPicture(g_Food))
	{
		g_Food.recipe.clear();
	}
	PutOnRack(g_Food, g_Quality);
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

bool Cooking_Start(const std::vector<Ingredient>& items)
{
	const int id = FoodSystem_RequestDish(items);
	if (id < 0)
	{
		return false;
	}
	g_Active = true;
	g_RequestId = id;
	g_HasFood = false;
	g_HasPrev = false;
	g_Finished = false;
	g_Game.reset();
	g_Items = items;
	g_Names = RecipeNames(items);
	return true;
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

	if (g_Plating)
	{
		UpdatePlating(real_delta_time);
		return;		// before Backspace: a cooked dish can't be cancelled
	}

	if (InputKeyboard_IsTrigger(KK_BACK))
	{
		Cooking_Cancel();
		return;
	}

	if (!g_HasFood)
	{
		if (const FoodResult* r = FoodSystem_FindResult(g_RequestId))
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
		if (g_HasFood)
		{
			g_Game = CookingGame_CreateFor(g_Food);
			g_HasPrev = false;
		}
		return;
	}

	g_Game->Update(real_delta_time, ReadInput(real_delta_time));

	if (g_Game->IsDone())
	{
		StartPlating(Grade(g_Game->GetScore()));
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

const char* Cooking_GetIngredientNames()
{
	return g_Names.c_str();
}

const FoodData* Cooking_GetFinished()
{
	return g_Finished ? &g_Food : nullptr;
}

bool Cooking_IsPlating()
{
	return g_Active && g_Plating;
}

bool Cooking_IsActive()
{
	return g_Active;
}
