/*============================================================================
Contents   :  [debug_ui.cpp]

Author     : Chin Qing You
LastUpdate : 2026/09/21
-----------------------------------------------------------------------------

============================================================================*/
#include "debug_ui.h"
#include "debug_mode.h"

#ifdef _DEBUG

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "direct3d.h"
#include "imm.h"
#pragma comment(lib, "imm32")

#include "game.h"
#include "camera_free.h"
#include "game_object.h"

#include <filesystem>		
#include "food_ui.h"	
#include "battle_ui.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static bool g_Initialized = false;

static void LoadFonts()
{
	const char* japanese = "C:\\Windows\\Fonts\\meiryo.ttc";	// Meiryo
	const char* chinese = "C:\\Windows\\Fonts\\msyh.ttc";		// Microsoft YaHei
	const float size = 18.0f;

	ImGuiIO& io = ImGui::GetIO();

	if (!std::filesystem::exists(japanese))
	{
		return;		
	}
	io.Fonts->AddFontFromFileTTF(japanese, size);

	if (std::filesystem::exists(chinese))
	{
		ImFontConfig merge;
		merge.MergeMode = true;		// add to the font above instead of making a second font
		io.Fonts->AddFontFromFileTTF(chinese, size, &merge);
	}
}

static void (*g_DefaultSetImeData)(ImGuiContext*, ImGuiViewport*, ImGuiPlatformImeData*) = nullptr;

// ImGui calls this whenever its IME data changes, e.g. a text box starts or stops being typed in.
static void SetImeData(ImGuiContext* ctx, ImGuiViewport* viewport, ImGuiPlatformImeData* data)
{
	HWND hwnd = (HWND)viewport->PlatformHandleRaw;
	if (hwnd)
	{
		// Typing: give the window its IME back. It remembers if Japanese/Chinese was on.
		// Not typing: no IME at all, so every key arrives as a plain key.
		::ImmAssociateContextEx(hwnd, nullptr, data->WantVisible ? IACE_DEFAULT : 0);
	}
	if (g_DefaultSetImeData)
	{
		g_DefaultSetImeData(ctx, viewport, data);   // ImGui's own: places the IME window at the text box
	}
}

bool DebugUI_Initialize(HWND hWnd)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();

	const float dpi_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST));
	ImGuiStyle& style = ImGui::GetStyle();
	style.ScaleAllSizes(dpi_scale);
	style.FontScaleDpi = dpi_scale;

	LoadFonts();

	if (!ImGui_ImplWin32_Init(hWnd))
	{
		return false;
	}

	ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
	g_DefaultSetImeData = platform_io.Platform_SetImeDataFn;
	platform_io.Platform_SetImeDataFn = SetImeData;

	if (!ImGui_ImplDX11_Init(Direct3D_GetDevice(), Direct3D_GetDeviceContext()))
	{
		return false;
	}

	g_Initialized = true;
	return true;
}

void DebugUI_Finalize()
{
	if (!g_Initialized)
	{
		return;
	}

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	g_Initialized = false;
}

bool DebugUI_ProcessMessage(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	// WndProc receives messages before Initialize runs (window creation)
	if (!g_Initialized)
	{
		return false;
	}

	return ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam) != 0;
}

void DebugUI_Begin()
{
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
}

void DebugUI_Draw()
{
	FoodUI_Draw();
	BattleUI_Draw();

	if (!DebugMode_IsActive()) { return; }
	Game_DrawDebugUI();
	FreeCamera_Get().DrawDebugUI();
	GameObject_DrawDebugUI();
}

void DebugUI_End()
{
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

bool DebugUI_WantsInput()
{
	const ImGuiIO& io = ImGui::GetIO();
	return io.WantCaptureMouse || io.WantCaptureKeyboard;
}

bool DebugUI_WantsTextInput()
{
	if (!g_Initialized)
	{
		return false;
	}

	return ImGui::GetIO().WantTextInput;
}

#else // Release: stubs

bool DebugUI_Initialize(HWND) { return true; }
void DebugUI_Finalize() {}
bool DebugUI_ProcessMessage(HWND, UINT, WPARAM, LPARAM) { return false; }
void DebugUI_Begin() {}
void DebugUI_Draw() {}
void DebugUI_End() {}
bool DebugUI_WantsInput() { return false; }
bool DebugUI_WantsTextInput() { return false; }

#endif