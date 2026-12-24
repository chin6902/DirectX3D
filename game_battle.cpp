/*============================================================================
Contents   :  [game_battle.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/01
-----------------------------------------------------------------------------

============================================================================*/
#include "game_battle.h"

#include <unordered_map>

#include "FoodData.h"
#include "BattleRules.h"
#include "game_event.h"
#include "projectile.h"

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

static std::unordered_map<std::string, int> g_TimesServed;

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

static const string& ServeKey(const FoodData& food)
{
	return food.canonical.empty() ? food.name : food.canonical;
}

static int TimesServed(const FoodData& food)
{
	const auto it = g_TimesServed.find(ServeKey(food));
	return (it == g_TimesServed.end()) ? 0 : it->second;
}

static void StartOrder(int index)
{
	g_OrderIndex = index % OrderCount();
    g_OrderTime = GetOrder(g_OrderIndex).seconds;
}

static void NextOrder()
{
	StartOrder(g_OrderIndex + 1);
	g_OrderNumber++;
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
	if (g_Player.Damage(damage))
	{
		GameEvent_Post(kGameEvent_PlayerDefeated);
	}
}

static bool CollectServe(const int slots[], int count, ServeFood foods[])
{
	if (count < 1 || count > MAX_SERVE)
	{
		return false;
	}
	for (int i = 0; i < count; i++)
	{
		const int s = slots[i];
		if (s < 0 || s >= INVENTORY_SIZE || !g_SlotUsed[s])
		{
			return false;
		}
		for (int j = 0; j < i; j++)
		{
			if (slots[j] == s)
			{
				return false;
			}
		}
		foods[i].food = &Battle_GetSlot(s);
		foods[i].quality = Battle_GetSlotQuality(s);
		foods[i].timesServed = TimesServed(g_Slots[s]);
	}
	return true;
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

	g_TimesServed.clear();
	g_Pending = PendingServe{};
	g_LastServe = ServeResult{};
	g_LandedListener = GameEvent_Subscribe(kGameEvent_ServeLanded, []() { OnServeLanded(); });

	g_OrderNumber = 1;
	StartOrder(0);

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

	if(g_Pending.active)
	{ 
		return;
	}

	g_OrderTime -= delta_time;
	if (g_OrderTime <= 0.0f)
	{
		const Order& order = GetOrder(g_OrderIndex);
		DamagePlayer(order.attack);
		g_Message = "Time's up! The boss attacks you.";
		NextOrder();
	}
}

bool Battle_Serve(const int slots[], int count)
{
	ServeFood foods[MAX_SERVE]; 
	if (g_Pending.active || Battle_IsWon() || Battle_IsLost() || !CollectServe(slots, count, foods))
	{
		return false;
	}

	const Order& order = GetOrder(g_OrderIndex);
	g_Pending.result = JudgeServe(order, foods, count, g_Opening);
	g_Pending.message = ServeMessage(order, g_Pending.result, foods, count);
	g_Pending.thrown = count;
	g_Pending.landed = 0;
	g_Pending.active = true;
	g_Pending.firstFood = *foods[0].food;

	for (int i = 0; i < count; i++)
	{
		const FoodData& food = g_Slots[slots[i]];
		g_TimesServed[ServeKey(food)]++;
		Projectile_Serve(food, i);
		g_SlotUsed[slots[i]] = false;
	}

	g_Message = "Served!";
	return true;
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

ServeResult Battle_PreviewServe(const int slots[], int count)
{
	ServeFood foods[MAX_SERVE];
	if (!CollectServe(slots, count, foods))
	{
		return ServeResult{};
	}
	return JudgeServe(GetOrder(g_OrderIndex), foods, count, g_Opening);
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
