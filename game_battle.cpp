/*============================================================================
Contents   :  [game_battle.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/01
-----------------------------------------------------------------------------

============================================================================*/
#include "game_battle.h"

#include "FoodData.h"
#include "BattleRules.h"
#include "game_event.h"
#include "projectile.h"
#include "game_audio.h"

static const float BOSS_HP = 100.0f;
static const float PLAYER_HP = 50.0f;

static Health g_Boss;
static Health g_Player;

static int   g_OrderIndex = 0;		// row in the order table
static int   g_OrderNumber = 1;		// shown to the player
static float g_OrderTime = 0.0f;	// seconds left

static FoodData g_Slots[INVENTORY_SIZE];
static bool     g_SlotUsed[INVENTORY_SIZE] = {};

static CookQuality g_SlotQuality[INVENTORY_SIZE] = {};

static string g_Message;

// Hidden orders: what the player knows about the four tastes of this order
static const float kRevealAt[] = { 0.6f, 0.3f };		// a hidden taste shows at 60 % and at 30 % of the time left
static const int   kRevealCount = sizeof(kRevealAt) / sizeof(kRevealAt[0]);
static const float NEW_SECONDS = 2.5f;
static const float LOW_TIME = 10.0f;

static OrderPicker g_Picker;
static std::mt19937 g_Random{ std::random_device{}() };

static bool  g_Known[TASTE_COUNT] = {};
static float g_NewTimer[TASTE_COUNT] = {};
static int   g_NextReveal = 0;

struct PendingServe
{
	bool		active = false;
	int			thrown = 0;
	int			landed = 0;
	ServeResult result{};
	string		message{};
	FoodData    firstFood{};
};

static PendingServe g_Pending{};
static ServeResult g_LastServe{};
static FoodData g_LastFood{};
static int g_Opening = kOpening_None;
static int g_LandedListener = -1;

static void Reveal(int taste)
{
	if (!g_Known[taste])
	{
		g_Known[taste] = true;
		g_NewTimer[taste] = NEW_SECONDS;
		GameAudio_Play(SND_REVEAL);
	}
}

// The next taste that the order needs and the player doesn't know yet
static void RevealNextHidden()
{
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (GetOrder(g_OrderIndex).need.value[k] > 0 && !g_Known[k])
		{
			Reveal(k);
			return;
		}
	}
}

static void StartOrder(int index)
{
	g_OrderIndex = index;
	g_OrderTime = Battle_GetOrderSeconds();

	for (int k = 0; k < TASTE_COUNT; k++)
	{
		g_Known[k] = (k == GetOrder(g_OrderIndex).shown);
		g_NewTimer[k] = 0.0f;
	}
	g_NextReveal = 0;
}

static void NextOrder()
{
	g_OrderNumber++;
	StartOrder(PickOrder(g_Picker, g_OrderNumber, g_Random));
}

static int FindFreeSlot()
{
	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		if (!g_SlotUsed[i])
		{
			return i;
		}
	}

	return -1;
}

static void DamagePlayer(float damage)
{
	GameAudio_Play(SND_HURT);
	if (g_Player.Damage(damage))
	{
		GameEvent_Post(kGameEvent_PlayerDefeated);
	}
}

// Slot 0 leaves, the others move up
static void RemoveFront()
{
	for (int i = 0; i + 1 < INVENTORY_SIZE; i++)
	{
		g_Slots[i] = g_Slots[i + 1];
		g_SlotQuality[i] = g_SlotQuality[i + 1];
		g_SlotUsed[i] = g_SlotUsed[i + 1];
	}
	g_SlotUsed[INVENTORY_SIZE - 1] = false;
}

static void ApplyServe()
{
	const ServeResult& r = g_Pending.result;
	g_Pending.active = false;
	g_LastServe = r;
	g_LastFood = g_Pending.firstFood;
	g_Message = g_Pending.message;

	if (r.damage > 0.0f && g_Boss.Damage(r.damage))
	{
		GameEvent_Post(kGameEvent_BossDefeated);
	}
	if (r.met || r.partial)
	{
		NextOrder();
	}
	else
	{
		// The boss tasted it: every taste in the dish is known now
		for (int k = 0; k < TASTE_COUNT; k++)
		{
			if (r.total.value[k] > 0)
			{
				Reveal(k);
			}
		}
	}
	GameEvent_Post(kGameEvent_ServeDone);
}

static void OnServeLanded()
{
	if (!g_Pending.active) return;

	g_Pending.landed++;
	if (g_Pending.landed >= g_Pending.thrown)
	{
		ApplyServe();
	}
}

void Battle_Initialize()
{
	g_Boss.Reset(BOSS_HP);
	g_Player.Reset(PLAYER_HP);

	g_Pending = PendingServe{};
	g_LastServe = ServeResult{};
	g_LandedListener = GameEvent_Subscribe(kGameEvent_ServeLanded, []() { OnServeLanded(); });

	g_OrderNumber = 1;
	StartOrder(PickOrder(g_Picker, g_OrderNumber, g_Random));

	g_Opening = kOpening_None;
	g_LastFood = FoodData{};

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		g_SlotUsed[i] = false;
	}

	g_Message.clear();
}

void Battle_Finalize()
{
	GameEvent_Unsubscribe(g_LandedListener);
	g_LandedListener = -1;
}

void Battle_Update(float delta_time)
{
	if (Battle_IsWon() || Battle_IsLost())
	{
		return;
	}

	for (float& t : g_NewTimer)
	{
		t -= delta_time;
	}

	if (g_Pending.active)
	{
		return;
	}

	const int secondsBefore = (int)g_OrderTime;
	g_OrderTime -= delta_time;

	if (g_OrderTime < LOW_TIME && g_OrderTime > 0.0f && (int)g_OrderTime != secondsBefore)
	{
		GameAudio_Play(SND_TIME_LOW);
	}
	if (g_NextReveal < kRevealCount && g_OrderTime <= Battle_GetOrderSeconds() * kRevealAt[g_NextReveal])
	{
		RevealNextHidden();
		g_NextReveal++;
	}
	if (g_OrderTime <= 0.0f)
	{
		const Order& order = GetOrder(g_OrderIndex);
		GameAudio_Play(SND_TIME_UP);
		DamagePlayer(order.attack);
		g_Message = "Time's up! The boss attacks you.";
		NextOrder();
	}
}

bool Battle_ServeFront()
{
	if (g_Pending.active || Battle_IsWon() || Battle_IsLost() || !g_SlotUsed[0])
	{
		return false;
	}

	const Order& order = GetOrder(g_OrderIndex);
	const FoodData& dish = g_Slots[0];
	g_Pending.result = JudgeDish(order, dish, g_SlotQuality[0], g_Opening);
	g_Pending.message = DishMessage(order, dish, g_Pending.result, g_Known);
	g_Pending.thrown = 1;
	g_Pending.landed = 0;
	g_Pending.active = true;
	g_Pending.firstFood = dish;

	GameAudio_Play(SND_SERVE);
	Projectile_Serve(dish, 0);
	RemoveFront();		// last: dish points at slot 0

	g_Message = "Served!";
	return true;
}

void Battle_ThrowAwayFront()
{
	if (g_SlotUsed[0])
	{
		RemoveFront();
	}
}

bool Battle_IsRackFull()
{
	return FindFreeSlot() < 0;
}

bool Battle_AddDish(const FoodData& food, CookQuality quality)
{
	const int slot = FindFreeSlot();
	if (slot < 0)
	{
		return false;
	}
	g_Slots[slot] = food;
	g_SlotQuality[slot] = quality;
	g_SlotUsed[slot] = true;
	return true;
}

bool Battle_IsWon()
{
	return g_Boss.IsDead();
}

bool Battle_IsLost()
{
	return g_Player.IsDead();
}

CookQuality Battle_GetSlotQuality(int slot)
{
	return g_SlotQuality[slot];
}

void Battle_SetMessage(const char* message)
{
	g_Message = message;
}

ServeResult Battle_PreviewFront()
{
	return g_SlotUsed[0] ? JudgeDish(GetOrder(g_OrderIndex), g_Slots[0], g_SlotQuality[0], g_Opening) : ServeResult{};
}

bool Battle_IsTasteKnown(int taste)
{
	return g_Known[taste];
}

bool Battle_IsTasteNew(int taste)
{
	return g_NewTimer[taste] > 0.0f;
}

const ServeResult& Battle_GetLastServe()
{
	return g_LastServe;
}

void Battle_SetOpening(int kind)
{
	const bool started = (kind != kOpening_None && kind != g_Opening);
	g_Opening = kind;
	if (started)
	{
		GameEvent_Post(kGameEvent_OpeningStarted);
	}
}

int Battle_GetOpening()
{
	return g_Opening;
}

bool Battle_IsOpening()
{
	return g_Opening != kOpening_None;
}

const FoodData* Battle_GetSpitBack()
{
	const bool miss = !g_LastServe.met && !g_LastServe.partial;
	return (miss && g_LastFood.isFood) ? &g_LastFood : nullptr;
}

float Battle_GetOrderSeconds()
{
	return GetOrder(g_OrderIndex).seconds * GetPace(g_OrderNumber).orderTime;
}

float Battle_GetBossWait()
{
	return GetPace(g_OrderNumber).bossWait;
}

const Order& Battle_GetOrder()
{
	return GetOrder(g_OrderIndex);
}

int Battle_GetOrderNumber()
{
	return g_OrderNumber;
}

float Battle_GetOrderTimeLeft()
{
	return g_OrderTime > 0.0f ? g_OrderTime : 0.0f;
}

const Health& Battle_GetBossHealth()
{
	return g_Boss;
}

const Health& Battle_GetPlayerHealth()
{
	return g_Player;
}

bool Battle_IsSlotUsed(int slot)
{
	return slot >= 0 && slot < INVENTORY_SIZE && g_SlotUsed[slot];
}

const FoodData& Battle_GetSlot(int slot)
{
	return g_Slots[slot];
}

const char* Battle_GetMessage()
{
	return g_Message.c_str();
}

void Battle_DamagePlayer(float damage)
{
	if (Battle_IsWon())
	{
		return;
	}
	DamagePlayer(damage);
}

bool Battle_IsServing()
{
	return g_Pending.active;
}
