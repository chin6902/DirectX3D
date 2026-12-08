/*============================================================================
Contents   :  [battle_ui.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/01
-----------------------------------------------------------------------------

============================================================================*/
#include "battle_ui.h"

#ifdef _DEBUG	

#include <cstdio>

#include "imgui.h"
#include "game_battle.h"
#include "BattleRules.h"
#include "enemy_manager.h"
#include "game_enemy.h"
#include "player_mode.h"

static bool g_Visible = false;
static bool g_Selected[INVENTORY_SIZE] = {};

static const ImVec4 COLOR_OK = ImVec4(0.45f, 0.85f, 0.45f, 1.0f);
static const ImVec4 COLOR_LOW = ImVec4(0.95f, 0.45f, 0.35f, 1.0f);
static const ImVec4 COLOR_NOTE = ImVec4(0.95f, 0.75f, 0.35f, 1.0f);


void BattleUI_SetVisible(bool visible)
{
	g_Visible = visible;

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		g_Selected[i] = false;
	}
}

static void DrawHealthBar(const char* label, const Health& health, const ImVec4& color)
{
	char overlay[64];
	snprintf(overlay, sizeof(overlay), "%s %d / %d", label, health.Display(), (int)health.max);

	ImGui::PushStyleColor(ImGuiCol_PlotHistogram, color);
	ImGui::ProgressBar(health.Fraction(), ImVec2(-1.0f, 0.0f), overlay);
	ImGui::PopStyleColor();
}

static void DrawFocusGauge()
{
	const float gauge = PlayerMode_GetFocusGauge();
	const bool  focus = (PlayerMode_Get() == kInput_Focus);

	char overlay[64];
	snprintf(overlay, sizeof(overlay), focus ? "FOCUS  %.0f%%" : "Focus %.0f%%  (Enter)", gauge * 100.0f);

	// Blue while in Focus, grey when there is not enough to start.
	ImVec4 color = focus ? ImVec4(0.35f, 0.60f, 0.95f, 1.0f)
		: PlayerMode_CanFocus() ? ImVec4(0.55f, 0.55f, 0.75f, 1.0f)
		: ImVec4(0.40f, 0.40f, 0.40f, 1.0f);

	ImGui::PushStyleColor(ImGuiCol_PlotHistogram, color);
	ImGui::ProgressBar(gauge, ImVec2(-1.0f, 0.0f), overlay);
	ImGui::PopStyleColor();
}

static void DrawOrder()
{
	const Order& order = Battle_GetOrder();

	ImGui::Text("Order %d", Battle_GetOrderNumber());
	ImGui::SameLine();

	// The time turns red in the last 10 seconds.
	float time = Battle_GetOrderTimeLeft();
	ImGui::TextColored(time < 10.0f ? COLOR_LOW : COLOR_OK, "%.0f s", time);

	// Only the tastes the order asks for.
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (order.need.value[k] > 0)
		{
			ImGui::SameLine();
			ImGui::Text("  %s %d", TasteName(k), order.need.value[k]);
		}
	}

	if (order.ingredient[0] != '\0')
	{
		ImGui::TextColored(COLOR_NOTE, "Must contain: %s", order.ingredient);
	}
	if (order.cuisine[0] != '\0')
	{
		ImGui::TextColored(COLOR_NOTE, "Cuisine: %s (other cuisines do half damage)", order.cuisine);
	}
}

static int CountSelected()
{
	int count = 0;
	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		if (g_Selected[i]) count++;
	}

	return count;
}

static void DrawInventory()
{
	ImGui::Text("Dishes (select 1 to %d):", MAX_SERVE);

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		ImGui::PushID(i);

		if (!Battle_IsSlotUsed(i))
		{
			g_Selected[i] = false;		// the dish was served or thrown away
			ImGui::TextDisabled("  %d  (empty)", i + 1);
			ImGui::PopID();
			continue;
		}

		const FoodData& f = Battle_GetSlot(i);

		// A 4th dish can't be selected.
		bool canSelect = g_Selected[i] || CountSelected() < MAX_SERVE;
		ImGui::BeginDisabled(!canSelect);
		ImGui::Checkbox("##select", &g_Selected[i]);
		ImGui::EndDisabled();

		ImGui::SameLine();
		ImGui::Text("%s", f.name.c_str());
		ImGui::SameLine();
		ImGui::TextDisabled("[%s]  sweet %d  salty %d  sour %d  spicy %d",
			f.cuisine.c_str(), f.sweet, f.salty, f.sour, f.spicy);

		ImGui::PopID();
	}
}

// Total of the selected dishes next to what the order needs:
// green when a taste is reached, red when it is still too low.
static void DrawSelectedTotal(const FoodData* foods[], int count)
{
	const Order& order = Battle_GetOrder();
	Taste total = AddTaste(foods, count);

	ImGui::Text("Selected:");
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (order.need.value[k] == 0)
		{
			continue;
		}
		bool reached = total.value[k] >= order.need.value[k];

		ImGui::SameLine();
		ImGui::TextColored(reached ? COLOR_OK : COLOR_LOW, " %s %d / %d",
			TasteName(k), total.value[k], order.need.value[k]);
	}
	ImGui::SameLine();
	ImGui::TextDisabled("  x%g", count > 0 ? DishMultiplier(count) : 0.0f);
}

static void DrawServe()
{
	// Collect the selected slots and their dishes.
	int slots[MAX_SERVE];
	const FoodData* foods[MAX_SERVE];
	int count = 0;

	for (int i = 0; i < INVENTORY_SIZE && count < MAX_SERVE; i++)
	{
		if (g_Selected[i] && Battle_IsSlotUsed(i))
		{
			slots[count] = i;
			foods[count] = &Battle_GetSlot(i);
			count++;
		}
	}

	DrawSelectedTotal(foods, count);

	ImGui::BeginDisabled(count == 0);
	if (ImGui::Button("Serve", ImVec2(ImGui::GetFontSize() * 8.0f, 0.0f)))
	{
		if (Battle_Serve(slots, count))
		{
			for (int i = 0; i < INVENTORY_SIZE; i++)
			{
				g_Selected[i] = false;
			}
		}
	}
	ImGui::EndDisabled();
}

void BattleUI_Draw()
{
	if (!g_Visible) return;

	ImGuiIO& io = ImGui::GetIO();
	const float font = ImGui::GetFontSize();

	// Top right, so it does not cover the Food panel (bottom left).
	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - font * 33.0f, font), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(font * 32.0f, font * 22.0f), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Battle"))
	{
		DrawHealthBar("Boss", Battle_GetBossHealth(), ImVec4(0.80f, 0.30f, 0.30f, 1.0f));
		if (const GameEnemy* boss = EnemyManager_FindFirst(kEnemyType_Boss))
		{
			ImGui::TextDisabled("Boss state: %s", boss->GetStateName());
		}
		DrawHealthBar("You", Battle_GetPlayerHealth(), ImVec4(0.35f, 0.70f, 0.40f, 1.0f));
		ImGui::Separator();

		DrawOrder();
		ImGui::Separator();

		DrawInventory();
		ImGui::Separator();

		DrawServe();

		const char* message = Battle_GetMessage();
		if (message[0] != '\0')
		{
			ImGui::Separator();
			ImGui::TextWrapped("%s", message);
		}
	}
	ImGui::End();
}

#else

void BattleUI_SetVisible(bool) {}
void BattleUI_Draw() {}
void FoodUI_Open() {}, 
void FoodUI_Close() {}, 
bool FoodUI_IsOpen() { return false; }

#endif
