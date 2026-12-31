/*============================================================================
Contents   :  [player_mode.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/08
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>

#include "player_mode.h"
#include "game_time.h"
#include "input_keyboard.h"
#include "input_mouse.h"
#include "food_ui.h"
#include "cooking.h"
#include "basket.h"

static constexpr float FOCUS_SECONDS = 15.0f;
static constexpr float REFILL_SECONDS = 6.0f;
static constexpr float FOCUS_MIN_START = 0.25f;
static constexpr float INSPECT_COOLDOWN = 1.0f;		
static constexpr float INSPECT_SECONDS = 5.0f;

static const float kModeTimeScale[kInput_Max] = {
	1.0f,   // kInput_Explore
	0.2f,   // kInput_Focus
	0.3f,   // kInput_Cooking
	0.25f,  // kInput_Inspect
};

static InputMode g_Mode = kInput_Explore;
static float g_Gauge = 1.0f;
static bool g_MouseLook = false;
static float g_InspectWait = 0.0f;

static void UpdateMouseMode()
{
	const bool alt = InputKeyboard_IsPress(KK_LEFTALT);
	g_MouseLook = (g_Mode == kInput_Explore || g_Mode == kInput_Inspect) && !alt;

	const bool lock = (g_Mode != kInput_Focus) && !alt;
	if (lock != InputMouse_IsRelative())
	{
		InputMouse_SetMode(lock ? MOUSE_POSITION_MODE_RELATIVE : MOUSE_POSITION_MODE_ABSOLUTE);
	}
}

static void SetMode(InputMode mode)
{
	g_Mode = mode;
	GameTime_SetScale(kModeTimeScale[mode]);
}

void PlayerMode_Initialize()
{
	g_Gauge = 1.0f;
	g_MouseLook = false;
	g_InspectWait = 0.0f;
	SetMode(kInput_Explore);
}

void PlayerMode_Finalize()
{
	GameTime_SetScale(1.0f);
	InputMouse_SetMode(MOUSE_POSITION_MODE_ABSOLUTE);
	g_MouseLook = false;
}

void PlayerMode_Update(float real_delta_time)
{
	switch (g_Mode)
	{
	case kInput_Explore:
		g_Gauge = std::min(1.0f, g_Gauge + real_delta_time / REFILL_SECONDS);

		// Waiting for the AI: the player keeps moving. When the answer is here, the minigame starts.
		Cooking_Update(real_delta_time);
		if (Cooking_IsCooking())
		{
			SetMode(kInput_Cooking);
			break;
		}

		if (InputKeyboard_IsTrigger(KK_ENTER) && PlayerMode_CanFocus())
		{
			SetMode(kInput_Focus);
			FoodUI_Open();
			break;
		}

		g_InspectWait -= real_delta_time;
		if (InputMouse_IsPress(MOUSE_BUTTON_RIGHT) && g_InspectWait <= 0.0f)
		{
			SetMode(kInput_Inspect);
		}
		break;
	case kInput_Inspect:
		g_Gauge = std::max(g_Gauge - real_delta_time / INSPECT_SECONDS, 0.0f);
		GameTime_SetScale(g_Gauge > 0.0f ? kModeTimeScale[kInput_Inspect] : 1.0f);
		
		// A dish that waits for its picture still gets done. The minigame waits until you let go.
		if (Cooking_IsPlating())
		{
		Cooking_Update(real_delta_time);
		}
		if (!InputMouse_IsPress(MOUSE_BUTTON_RIGHT))
		{
			g_InspectWait = INSPECT_COOLDOWN;
			SetMode(kInput_Explore);
		}
		break;
	case kInput_Focus:
		g_Gauge -= real_delta_time / FOCUS_SECONDS;

		if (g_Gauge <= 0.0f)
		{
			g_Gauge = 0.0f;
			FoodUI_Close();
			SetMode(kInput_Explore);
		}
		else if (!FoodUI_IsOpen())
		{
			const int id = FoodUI_TakeSentId();
			if (id >= 0)
			{
				Basket_WaitForTyped(id);
			}
			SetMode(kInput_Explore);
		}
		break;
	case kInput_Cooking:
		Cooking_Update(real_delta_time);
		if (!Cooking_IsCooking())
		{
			SetMode(kInput_Explore);
		}
		break;
	default:
		break;
	}

	UpdateMouseMode();
}

InputMode PlayerMode_Get()
{
	return g_Mode;
}

float PlayerMode_GetFocusGauge()
{
	return g_Gauge;
}

bool PlayerMode_CanFocus()
{
	return g_Gauge >= FOCUS_MIN_START && Basket_CanType();
}

bool PlayerMode_IsMouseLook()
{
	return g_MouseLook && InputMouse_IsRelative();
}
