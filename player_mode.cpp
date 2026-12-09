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

static constexpr float FOCUS_SECONDS = 8.0f;
static constexpr float REFILL_SECONDS = 12.0f;
static constexpr float FOCUS_MIN_START = 0.25f;

static const float kModeTimeScale[kInput_Max] = {
	1.0f,   // kInput_Explore
	0.2f,   // kInput_Focus
	1.0f,   // kInput_Cooking
};

static InputMode g_Mode = kInput_Explore;
static float g_Gauge = 1.0f;
static bool g_MouseLook = false;

static void UpdateMouseMode()
{
	const bool want = (g_Mode == kInput_Explore) && !InputKeyboard_IsPress(KK_LEFTALT);
	if (want != g_MouseLook)
	{
		g_MouseLook = want;
		InputMouse_SetMode(want ? MOUSE_POSITION_MODE_RELATIVE : MOUSE_POSITION_MODE_ABSOLUTE);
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

		if (InputKeyboard_IsTrigger(KK_ENTER) && PlayerMode_CanFocus())
		{
			SetMode(kInput_Focus);
			FoodUI_Open();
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
			SetMode(kInput_Explore);
		}
		break;

	case kInput_Cooking:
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
	return g_Gauge >= FOCUS_MIN_START;
}

bool PlayerMode_IsMouseLook()
{
	return g_MouseLook;
}
