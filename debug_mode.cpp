/*============================================================================
Contents   :  [debug_mode.cpp]

Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------

============================================================================*/
#include "debug_mode.h"

#ifdef _DEBUG

#include "input_keyboard.h"
#include "debug_ui.h"
#include "camera_manager.h"
#include "camera_free.h"
#include "player_camera.h"

static bool g_IsActive = false;
static bool g_IsFreeCamera = false;

static void SetFreeCamera(bool on)
{
	g_IsFreeCamera = on;

	if (on)
	{
		FreeCamera_Get().CopyFrom(PlayerCamera_Get());   
		CameraManager_SetActive(&FreeCamera_Get());
	}
	else
	{
		CameraManager_SetActive(&PlayerCamera_Get());
	}
}

void DebugMode_Update()
{
	if (DebugUI_WantsTextInput()) { return; }  

	if (InputKeyboard_IsTrigger(KK_F1))
	{
		g_IsActive = !g_IsActive;

		if (!g_IsActive && g_IsFreeCamera) { SetFreeCamera(false); }
	}

	if (g_IsActive && InputKeyboard_IsTrigger(KK_F2))
	{
		SetFreeCamera(!g_IsFreeCamera);
	}
}

bool DebugMode_IsActive()
{
	return g_IsActive;
}

bool DebugMode_IsFreeCamera()
{
	return g_IsFreeCamera;
}

#endif