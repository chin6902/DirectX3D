/*============================================================================
Contents   :  [BattleRules.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/09
-----------------------------------------------------------------------------

============================================================================*/
#ifndef BATTLE_RULES_H
#define BATTLE_RULES_H

#include <random>
#include "FoodData.h"

const int MAX_SERVE = 3;
const int AVOID_FROM = 2;			// "NO sweet": 0 or 1 is still fine
const int EXTREME_FROM = 8;			// a need this high is an EXTREME order

enum OpeningKind
{
	kOpening_None,
	kOpening_Rest,
	kOpening_Chance,
	kOpening_Max,
};

struct OpeningRow
{
	const char* popup = "";
	float multiplier{};
	float maxScale{};
};

enum TasteIndex
{
	TASTE_SWEET,
	TASTE_SALTY,
	TASTE_SOUR,
	TASTE_SPICY,
	TASTE_COUNT
};

struct Taste
{
	int value[TASTE_COUNT]{}; 
};

enum CookQuality
{
	kCook_Bad,
	kCook_Good,
	kCook_Perfect,
	kCook_Max,
};

struct Order
{
	int			level = 1;				// 1 easy .. 3 hard, see PaceRow
	const char* say = "";				// what the boss says
	Taste		need;
	int			avoid = -1;				// this taste must stay under AVOID_FROM. -1 = none
	const char* wish = "";				// a tag like "seafood": bonus damage, never required
	const char* ingredient = "";
	const char* cuisine = "";
	float		seconds = 45.0f;
	float		damage = 10.0f;
	float		attack = 1.0f;
	int		    shown = TASTE_SWEET;
};

struct ServeFood
{
	const FoodData* food = nullptr;
	CookQuality		quality = kCook_Good;
	int				timesServed = 0;
};

struct ServeResult
{
	Taste total;
	bool  tasteOK[TASTE_COUNT] = {};
	bool  ingredientOK = true;
	bool  cuisineOK = true;
	bool  met = false;
	bool  partial = false;
	bool  critical = false;
	bool  signature = false;
	bool  firstTime = false;
	bool  perfect = false;
	bool  avoidOK = true;
	bool  wishOK = false;
	bool  delicious = false;
	int   opening = kOpening_None;
	float perFood = 0.0f;
	float damage = 0.0f;
};

const char* TasteName(int taste);

int OrderCount();
const Order& GetOrder(int index);

struct PaceRow
{
	int fromOrder;
	float bossWait;
	float orderTime;
	int   level;
};

// Which order comes next: random, but no row twice before its level is used up
struct OrderPicker
{
	vector<bool> used;
	int last = -1;
};
int PickOrder(OrderPicker& picker, int orderNumber, mt19937& random);

const PaceRow& GetPace(int orderNumber);

float CookMultiplier(CookQuality quality);
float HarmonyMultiplier(int harmony);			// 8 or more: Delicious x1.3
const char* CookQualityName(CookQuality quality);

int StrongestTaste(const FoodData& food);

Taste TasteOf(const FoodData& food);
Taste AddTaste(const FoodData* foods[], int count);

float TierMultiplier(const string& kind); // ingredient 0.5, dish 1.0, signature 1.5, refused 0
float CreativityMultiplier(int timesServed); // 1st time 1.2, 2nd time 0.8, 3rd time 0.6

ServeResult JudgeServe(const Order& order, const ServeFood foods[], int count, int opening = kOpening_None);
ServeResult JudgeDish(const Order& order, const FoodData& dish, CookQuality quality, int opening = kOpening_None);

string ServeMessage(const Order& order, const ServeResult& result, const ServeFood foods[], int count);
string DishMessage(const Order& order, const FoodData& dish, const ServeResult& result, const bool known[TASTE_COUNT]);

const OpeningRow& GetOpening(int kind);               

#endif
