/*============================================================================
Contents   :  [game_battle.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/01
-----------------------------------------------------------------------------

============================================================================*/
#include "game_battle.h"

#include "food_system.h"
#include "AIService.h"		
#include "BattleRules.h"
#include "game_event.h"

static const float BOSS_HP = 100.0f;
static const float PLAYER_HP = 5.0f;	

static Health g_Boss;
static Health g_Player;

static int   g_OrderIndex = 0;		// row in the order table
static int   g_OrderNumber = 1;		// shown to the player
static float g_OrderTime = 0.0f;	// seconds left

static FoodData g_Slots[INVENTORY_SIZE];
static bool     g_SlotUsed[INVENTORY_SIZE] = {};

static int    g_LastResultId = 0;	
static string g_Message;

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

static void TakeNewDishes()
{
	for (int i = FoodSystem_GetResultCount() - 1; i >= 0; i--)
	{
		const FoodResult& r = FoodSystem_GetResult(i);
		if (r.id <= g_LastResultId)
		{
			continue; // already processed
		}
		g_LastResultId = r.id;

		if (!r.food.isFood)
		{
			continue;
		}

		int slot = FindFreeSlot();	
		if (slot < 0)
		{
			continue;
		}

		g_Slots[slot] = r.food;
		g_SlotUsed[slot] = true;
	}
}

static void DamagePlayer(float damage)
{
	if (g_Player.Damage(damage))
	{
		GameEvent_Post(kGameEvent_PlayerDeafeated);
	}
}

void Battle_Initialize()
{
	g_Boss.Reset(BOSS_HP);
	g_Player.Reset(PLAYER_HP);

	g_OrderNumber = 1;
	StartOrder(0);

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		g_SlotUsed[i] = false;
	}

	g_LastResultId = (FoodSystem_GetResultCount() > 0) ? FoodSystem_GetResult(0).id : 0;
	g_Message.clear();
}

void Battle_Finalize()
{

}

void Battle_Update(float delta_time)
{
	if (Battle_IsWon() || Battle_IsLost())
	{
		return;
	}

	TakeNewDishes();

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
	if (count < 1 || count > MAX_SERVE || Battle_IsWon() || Battle_IsLost())
	{
		return false;
	}

	// Check the selection before anything is used up.
	const FoodData* foods[MAX_SERVE];
	for (int i = 0; i < count; i++)
	{
		int s = slots[i];
		if (s < 0 || s >= INVENTORY_SIZE || !g_SlotUsed[s])
		{
			return false;
		}
		for (int j = 0; j < i; j++)
		{
			if (slots[j] == s)
			{
				return false;	// the same slot twice
			}
		}
		foods[i] = &g_Slots[s];
	}

	const Order& order = GetOrder(g_OrderIndex);
	ServeResult result = JudgeServe(order, foods, count);
	g_Message = ServeMessage(order, result, foods, count);	// before the slots are freed

	// Hit or miss, the served dishes are eaten.
	for (int i = 0; i < count; i++)
	{
		g_SlotUsed[slots[i]] = false;
	}

	if (result.met)
	{
		if (g_Boss.Damage(result.damage))
		{
			GameEvent_Post(kGameEvent_BossDefeated);
		}
		NextOrder();
	}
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
