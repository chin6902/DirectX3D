/*============================================================================
Contents   :  [basket.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#include "input_keyboard.h"
#include "texture.h"
#include "sprite.h"

#include <string>
#include <vector>

#include "basket.h"
#include "config.h"
#include "ingredient_icon.h"
#include "ingredient_drop.h"
#include "cooking.h"
#include "cooking_canvas.h"
#include "player_mode.h"
#include "food_system.h"
#include "game_battle.h"
#include "game_audio.h"
#include "AIService.h"
#include "info_card.h"

static constexpr float SLOT = 84.0f;
static constexpr float GAP = 8.0f;
static constexpr float LEFT = 32.0f;
static constexpr float TOP = SCREEN_HEIGHT - 32.0f - SLOT;
static constexpr float BORDER = 4.0f;
static constexpr float NOTE_SECONDS = 2.0f;

struct BasketSlot
{
	Ingredient item;
	bool       picked = false;
};

static std::vector<BasketSlot> g_Slots;		// the oldest first
static int         g_Charge = 0;
static int         g_TypedId = -1;
static std::string g_Note;
static float       g_NoteTimer = 0.0f;
static int         g_TexWhite = TEXTURE_INVALID_ID;

static void SetNote(const std::string& text)
{
	g_Note = text;
	g_NoteTimer = NOTE_SECONDS;
}

static void Refuse(const std::string& text)
{
	SetNote(text);
	GameAudio_Play(SND_REFUSE);
}

static bool AnyPicked()
{
	for (const BasketSlot& s : g_Slots)
	{
		if (s.picked)
		{
			return true;
		}
	}
	return false;
}

// The picked ones, or all of them when nothing is picked
static std::vector<Ingredient> GetChosen()
{
	const bool all = !AnyPicked();
	std::vector<Ingredient> items;
	for (const BasketSlot& s : g_Slots)
	{
		if (all || s.picked)
		{
			items.push_back(s.item);
		}
	}
	return items;
}

static void RemoveChosen()
{
	const bool all = !AnyPicked();
	std::erase_if(g_Slots, [all](const BasketSlot& s) { return all || s.picked; });
}

static void Cook()
{
	const std::vector<Ingredient> items = GetChosen();
	if (items.empty())
	{
		Refuse("The basket is empty");
	}
	else if (!HasMain(items))
	{
		Refuse("Needs a main to cook");
	}
	else if (Cooking_IsActive())
	{
		Refuse("One dish at a time");
	}
	else if (Battle_IsRackFull())
	{
		Refuse("No free plate: serve or throw one away");
	}
	else if (Cooking_Start(items))
	{
		RemoveChosen();
		GameAudio_Play(SND_COOK_START);
	}
}

static void ThrowAway()
{
	if (AnyPicked())
	{
		RemoveChosen();
		GameAudio_Play(SND_THROW_AWAY);
	}
	else if (Battle_IsSlotUsed(0))
	{
		Battle_ThrowAwayFront();
		GameAudio_Play(SND_THROW_AWAY);
	}
}

static void CheckTyped()
{
	const FoodResult* r = (g_TypedId >= 0) ? FoodSystem_FindResult(g_TypedId) : nullptr;
	if (!r)
	{
		return;
	}
	g_TypedId = -1;

	if (r->food.kind != "ingredient")
	{
		// A real dish is fine food, but here the player has to cook it
		Refuse(r->food.isFood ? "Ingredients only!" : RefusalReason(r->food));
		return;		// the charge is not used up
	}

	const Ingredient typed = IngredientFromFood(r->food);
	Ingredient pushed;
	if (Basket_Add(typed, &pushed))
	{
		IngredientDrop_Toss(pushed);
	}
	g_Charge = 0;		// a typed one doesn't count as a pickup
	SetNote(typed.name + "!");
	GameAudio_Play(SND_PICKUP);
}

void Basket_Initialize()
{
	g_Slots.clear();
	g_Charge = 0;
	g_TypedId = -1;
	g_Note.clear();
	g_NoteTimer = 0.0f;
	g_TexWhite = Texture_Load(L"assets/textures/white.png", false);
}

void Basket_Finalize()
{
	g_Slots.clear();
	Texture_Release(g_TexWhite);
}

void Basket_Update(float real_delta_time)
{
	g_NoteTimer -= real_delta_time;
	CheckTyped();

	if (PlayerMode_Get() == kInput_Focus)
	{
		return;		// the keys belong to the text box
	}

	for (int i = 0; i < (int)g_Slots.size(); i++)
	{
		if (InputKeyboard_IsTrigger(static_cast<Keyboard_Keys>(KK_D1 + i)))
		{
			g_Slots[i].picked = !g_Slots[i].picked;
			GameAudio_PlayPitched(SND_PICK, g_Slots[i].picked ? 1.0f : 0.8f);
			g_NoteTimer = 0.0f;		// show the normal hint again
		}
	}
	if (InputKeyboard_IsTrigger(KK_C))
	{
		Cook();
	}
	if (InputKeyboard_IsTrigger(KK_TAB) && !InputKeyboard_IsPress(KK_LEFTALT))		// not on Alt+Tab
	{
		ThrowAway();
	}
}

bool Basket_Add(const Ingredient& item, Ingredient* pushed)
{
	const bool full = (int)g_Slots.size() >= BASKET_SIZE;
	if (full)
	{
		*pushed = g_Slots.front().item;
		g_Slots.erase(g_Slots.begin());
	}
	g_Slots.push_back({ item, false });
	g_Charge = (g_Charge < TYPE_CHARGE) ? g_Charge + 1 : TYPE_CHARGE;
	return full;
}

int Basket_GetCount()
{
	return (int)g_Slots.size();
}

bool Basket_CanType()
{
	return g_Charge >= TYPE_CHARGE && g_TypedId < 0;
}

void Basket_WaitForTyped(int request_id)
{
	g_TypedId = request_id;
}

void Basket_Draw()
{
	SpriteDrawParams p;
	for (int i = 0; i < BASKET_SIZE; i++)
	{
		const float x = LEFT + i * (SLOT + GAP);
		const bool used = i < (int)g_Slots.size();

		// Border: gold = picked, otherwise the rarity
		if (used)
		{
			p.color = g_Slots[i].picked ? DirectX::XMFLOAT3{ 1.0f, 0.85f, 0.2f } : IngredientIcon_RarityColor(g_Slots[i].item.rarity);
			p.alpha = g_Slots[i].picked ? 1.0f : 0.6f;
			Sprite_Draw(g_TexWhite, x - BORDER, TOP - BORDER, SLOT + BORDER * 2.0f, SLOT + BORDER * 2.0f, p);
		}
		p.color = { 0.13f, 0.15f, 0.19f };
		p.alpha = used ? 1.0f : 0.5f;
		Sprite_Draw(g_TexWhite, x, TOP, SLOT, SLOT, p);

		if (used)
		{
			IngredientIcon_DrawSprite(g_Slots[i].item.icon, x + SLOT * 0.5f, TOP + SLOT * 0.44f, SLOT * 0.72f);
		}
	}
}

static std::string GetHint()
{
	if (g_NoteTimer > 0.0f) return g_Note;
	if (g_Slots.empty()) return "Pick up ingredients";

	const std::vector<Ingredient> items = GetChosen();
	if (!HasMain(items)) return AnyPicked() ? "Picked: no main  [Tab] throw away" : "Needs a main to cook";
	if (AnyPicked()) return "[C] cook " + std::to_string(items.size()) + "   [Tab] throw away " + std::to_string(items.size());
	return "[1-5] pick   [C] cook all";
}

void Basket_DrawText()
{
	Canvas_Begin(0.0f, 0.0f);
	Canvas_Text(LEFT, TOP - 34.0f, GetHint().c_str(), g_NoteTimer > 0.0f ? CanvasColor{ 255, 190, 80 } : CanvasColor{ 240, 235, 225 }, 20.0f);

	for (int i = 0; i < (int)g_Slots.size(); i++)
	{
		const float x = LEFT + i * (SLOT + GAP);
		const char key[2] = { (char)('1' + i), '\0' };
		Canvas_Text(x + 5.0f, TOP + 2.0f, key, g_Slots[i].picked ? CanvasColor{ 255, 215, 60 } : CanvasColor{ 160, 165, 175 }, 16.0f);
		Canvas_Text(x + 5.0f, TOP + SLOT - 18.0f, g_Slots[i].item.name.c_str(), { 245, 240, 230 }, 13.0f);
		InfoCard_DrawTasteNumbers(g_Slots[i].item.taste, x + SLOT - 3.0f, TOP + 2.0f);
	}

	if (PlayerMode_Get() == kInput_Inspect && !g_Slots.empty())
	{
		const float cardY = TOP - 44.0f - BASKET_CARD_H;
		for (int i = 0; i < (int)g_Slots.size(); i++)
		{
			InfoCard_DrawBasketItem(g_Slots[i].item, LEFT + i * (SLOT + GAP) - 2.0f, cardY, SLOT + 4.0f);
		}
		InfoCard_DrawTotal(GetChosen(), LEFT - 2.0f, cardY - 38.0f);
	}

	// The typing chance: three dots, then the key
	const float x = LEFT + BASKET_SIZE * (SLOT + GAP) + 12.0f;
	Canvas_Text(x, TOP + 4.0f, "Type", { 240, 235, 225 }, 16.0f);
	for (int i = 0; i < TYPE_CHARGE; i++)
	{
		Canvas_Circle(x + 8.0f + i * 20.0f, TOP + 38.0f, 7.0f, i < g_Charge ? CanvasColor{ 255, 190, 60 } : CanvasColor{ 75, 80, 90 });
	}
	if (g_TypedId >= 0)
	{
		Canvas_Text(x, TOP + 54.0f, "Asking...", { 255, 215, 120 }, 15.0f);
	}
	else if (Basket_CanType())
	{
		Canvas_Text(x, TOP + 54.0f, "[Enter]", { 255, 215, 120 }, 15.0f);
	}
}
