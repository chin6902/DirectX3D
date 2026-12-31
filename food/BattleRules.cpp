/*============================================================================
Contents   :  [BattleRules.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/09
-----------------------------------------------------------------------------

============================================================================*/
#include "BattleRules.h"

#include <cstdio>
#include <algorithm>

static const float kWrongCuisineScale = 0.5f;
static const float kCritical = 2.0f;
static const float kPartialShare = 0.7f;
static const float kPartialDamage = 0.5f;
static const float kWishDamage = 1.5f;

static const float kCreativity[] = { 1.2f, 0.8f, 0.6f };

struct Tier
{
	const char* kind;
	float multipler;
};

static const Tier kTiers[] =
{
	{ "ingredient", 0.5f },
	{ "dish",       1.0f },
	{ "signature",  1.5f },
};

static const OpeningRow kOpenings[kOpening_Max] =
{
	//popup               multiplier  maxScale
	{ "",                 1.0f,       4.0f },
	{ "REST x1.5",        1.5f,       4.0f },
	{ "CHANCE TIME! x2",  2.0f,       6.0f },
};

const OpeningRow& GetOpening(int kind)
{
	return kOpenings[(kind > kOpening_None && kind < kOpening_Max) ? kind : kOpening_None];
}

struct CookRow
{
	const char* name;
	float multiplier;
};

static const CookRow kCookRows[kCook_Max]
{
	{ "Bad",     0.8f },
	{ "Good",    1.0f },
	{ "Perfect", 1.2f },
};

static const Order kOrders[] =
{
	//lv  the boss says                    sweet salty sour spicy    avoid        wish       ingr. cuisine  seconds damage attack  shown
	{ 0, "Something hot, please.",      { { 0,   0,    0,   3 } },   -1,          "",        "",   "",      90.0f,  10.0f, 1.0f,  TASTE_SPICY },		// the first order of every fight
	// --- 1: one taste
	{ 1, "My sweet tooth hurts!",       { { 4,   0,    0,   0 } },   -1,          "",        "",   "",      75.0f,  12.0f, 1.0f,  TASTE_SWEET },
	{ 1, "Give me sea breeze.",         { { 0,   4,    0,   0 } },   -1,          "seafood", "",   "",      75.0f,  12.0f, 1.0f,  TASTE_SALTY },
	{ 1, "Make me pucker up!",          { { 0,   0,    4,   0 } },   -1,          "",        "",   "",      75.0f,  12.0f, 1.0f,  TASTE_SOUR },
	{ 1, "Breakfast! With sugar!",      { { 4,   0,    0,   0 } },   -1,          "egg",     "",   "",      75.0f,  12.0f, 1.0f,  TASTE_SWEET },
	// --- 2: two tastes (one hidden), or one taste and a limit
	{ 2, "Salty... and what else?",     { { 0,   3,    3,   0 } },   -1,          "",        "",   "",      80.0f,  14.0f, 1.0f,  TASTE_SOUR },
	{ 2, "Hot, with a surprise.",       { { 3,   0,    0,   3 } },   -1,          "",        "",   "",      80.0f,  14.0f, 1.0f,  TASTE_SPICY },
	{ 2, "I want to sweat!",            { { 0,   4,    0,   5 } },   -1,          "noodles", "",   "",      80.0f,  16.0f, 1.0f,  TASTE_SALTY },
	{ 2, "Sour, but not alone.",        { { 3,   0,    5,   0 } },   -1,          "",        "",   "",      80.0f,  16.0f, 1.0f,  TASTE_SOUR },
	{ 2, "I'm on a diet.",              { { 0,   0,    5,   0 } },   TASTE_SWEET, "",        "",   "",      80.0f,  15.0f, 1.0f,  TASTE_SOUR },
	{ 2, "My tongue is burnt.",         { { 0,   5,    0,   0 } },   TASTE_SPICY, "rice",    "",   "",      80.0f,  15.0f, 1.0f,  TASTE_SALTY },
	{ 2, "Dessert, no tricks!",         { { 6,   0,    0,   0 } },   TASTE_SALTY, "",        "",   "",      80.0f,  15.0f, 1.0f,  TASTE_SWEET },
	// --- 3: extreme, or three tastes
	{ 3, "BURN ME!",                    { { 0,   0,    0,   8 } },   -1,          "",        "",   "",      95.0f,  20.0f, 1.0f,  TASTE_SPICY },
	{ 3, "SUGAR RUSH!",                 { { 8,   0,    0,   0 } },   -1,          "",        "",   "",      95.0f,  20.0f, 1.0f,  TASTE_SWEET },
	{ 3, "SOUR POWER!",                 { { 0,   0,    8,   0 } },   -1,          "",        "",   "",      95.0f,  20.0f, 1.0f,  TASTE_SOUR },
	{ 3, "THE WHOLE OCEAN!",            { { 0,   8,    0,   0 } },   -1,          "seafood", "",   "",      95.0f,  20.0f, 1.0f,  TASTE_SALTY },
	{ 3, "Surprise me.",                { { 3,   3,    0,   3 } },   -1,          "",        "",   "",      95.0f,  18.0f, 1.0f,  TASTE_SALTY },
	{ 3, "Guess what I like.",          { { 0,   3,    3,   3 } },   -1,          "",        "",   "",      95.0f,  18.0f, 1.0f,  TASTE_SPICY },
	{ 3, "Everything but fire.",        { { 3,   3,    3,   0 } },   TASTE_SPICY, "",        "",   "",      95.0f,  20.0f, 1.0f,  TASTE_SWEET },
};

static const PaceRow kPace[]
{
	//from  boss wait  order time  level
	{ 1,    15.0f,     1.5f,         1 },
	{ 3,    13.0f,     1.3f,         2 },
	{ 6,    10.0f,     1.15f,        3 },
	{ 9,    7.0f,      1.0f,         3 },
};

static const int kOrderCount = sizeof(kOrders) / sizeof(kOrders[0]);
static const char* const kTasteNames[TASTE_COUNT] = { "sweet", "salty", "sour", "spicy" };

static bool Reaches(const Taste& total, const Taste& need, float share)
{
	for (int i = 0; i < TASTE_COUNT; i++)
	{
		if (total.value[i] < need.value[i] * share)
		{
			return false;
		}
	}
	return true;
}

const char* TasteName(int taste)
{
	if (taste < 0 || taste >= TASTE_COUNT)
	{
		return "?";
	}

	return kTasteNames[taste];
}

int OrderCount()
{
	return kOrderCount;
}

const Order& GetOrder(int index)
{
	index = index % kOrderCount;

	if (index < 0)
	{
		index += kOrderCount;
	}

	return kOrders[index];
}

const PaceRow& GetPace(int orderNumber)
{
	const PaceRow* found = &kPace[0];
	for (const PaceRow& row : kPace)
	{
		if (orderNumber >= row.fromOrder)
		{
			found = &row;
		}
	}

	return *found;
}

// How well the ingredients go together is the AI's opinion. It is only a bonus, never a "no".
struct HarmonyRow
{
	int   from;
	float multiplier;
};
static const HarmonyRow kHarmony[] =
{
	{ 8, 1.3f },		// Delicious!
	{ 4, 1.0f },
	{ 0, 0.8f },		// strange
};

float HarmonyMultiplier(int harmony)
{
	for (const HarmonyRow& row : kHarmony)
	{
		if (harmony >= row.from)
		{
			return row.multiplier;
		}
	}
	return 1.0f;
}

int PickOrder(OrderPicker& picker, int orderNumber, mt19937& random)
{
	if (orderNumber <= 1)
	{
		picker.used.assign(kOrderCount, false);
		picker.last = 0;
		return 0;
	}

	const int level = GetPace(orderNumber).level;
	vector<int> free;
	for (int round = 0; round < 2 && free.empty(); round++)
	{
		for (int i = 0; i < kOrderCount; i++)
		{
			if (kOrders[i].level != level)
			{
				continue;
			}
			if (round == 1)
			{
				picker.used[i] = false;		// this level is used up: start again
			}
			if (!picker.used[i] && i != picker.last)
			{
				free.push_back(i);
			}
		}
	}

	const int pick = free[uniform_int_distribution<int>(0, (int)free.size() - 1)(random)];
	picker.used[pick] = true;
	picker.last = pick;
	return pick;
}

float CookMultiplier(CookQuality quality)
{
	if (quality < 0 || quality >= kCook_Max)
	{
		return 1.0f;
	}

	return kCookRows[quality].multiplier;
}

const char* CookQualityName(CookQuality quality)
{
	if (quality < 0 || quality >= kCook_Max)
	{
		return "?";
	}

	return kCookRows[quality].name;
}

int StrongestTaste(const FoodData& food)
{
	const Taste t = TasteOf(food);
	int best = -1;
	int bestValue = 0;
	for (int i = 0; i < TASTE_COUNT; i++)
	{
		if (t.value[i] > bestValue)
		{
			best = i;
			bestValue = t.value[i];
		}
	}
	return best;
}

Taste TasteOf(const FoodData& food)
{
	Taste t;
	t.value[TASTE_SWEET] = food.sweet;
	t.value[TASTE_SALTY] = food.salty;
	t.value[TASTE_SOUR] = food.sour;
	t.value[TASTE_SPICY] = food.spicy;

	return t;
}

Taste AddTaste(const FoodData* foods[], int count)
{
	Taste total;

	for (int i = 0; i < count; i++)
	{
		Taste t = TasteOf(*foods[i]);
		for (int j = 0; j < TASTE_COUNT; j++)
		{
			total.value[j] += t.value[j];
		}
	}

	return total;
}

float TierMultiplier(const string& kind)
{
	for (const Tier& t : kTiers)
	{
		if (t.kind == kind)
		{
			return t.multipler;
		}
	}

	return 0.0f;
}

float CreativityMultiplier(int timesServed)
{
	const int last = (int)(sizeof(kCreativity) / sizeof(kCreativity[0])) - 1;
	return kCreativity[std::clamp(timesServed, 0, last)];
}

ServeResult JudgeServe(const Order& order, const ServeFood foods[], int count, int opening)
{
	ServeResult r;

	if (count < 1 || count > MAX_SERVE)
	{
		return r;
	}

	const FoodData* plain[MAX_SERVE]{};
	for (int i = 0; i < count; i++)
	{
		plain[i] = foods[i].food;
	}
	r.total = AddTaste(plain, count);

	for (int i = 0; i < TASTE_COUNT; i++)
	{
		r.tasteOK[i] = (r.total.value[i] >= order.need.value[i]);
	}


	if (order.ingredient[0] != '\0')
	{
		r.ingredientOK = false;
		for (int i = 0; i < count; i++)
		{
			if (HasIngredient(*foods[i].food, order.ingredient))
			{
				r.ingredientOK = true;
			}
		}
	}

	if (order.cuisine[0] != '\0')
	{
		for (int i = 0; i < count; i++)
		{
			if (foods[i].food->cuisine != order.cuisine)
			{
				r.cuisineOK = false;
			}
		}
	}

	r.met = r.ingredientOK && Reaches(r.total, order.need, 1.0f);
	r.partial = !r.met && r.ingredientOK && Reaches(r.total, order.need, kPartialShare);
	r.critical = r.met && count == 1;

	float sum{};
	for (int i = 0; i < count; i++)
	{
		const ServeFood& f = foods[i];
		sum += TierMultiplier(f.food->kind) * CreativityMultiplier(f.timesServed) * CookMultiplier(f.quality);

		if (f.food->kind == "signature") r.signature = true;
		if (f.timesServed == 0) r.firstTime = true;
		if (f.quality == kCook_Perfect) r.perfect = true;
	}
	r.perFood = sum / count;

	if (!r.met && !r.partial)
	{
		return r;
	}

	float damage = order.damage * r.perFood;
	if (r.critical) damage *= kCritical;
	if (r.partial) damage *= kPartialDamage;
	if (!r.cuisineOK) damage *= kWrongCuisineScale;

	const OpeningRow& open = GetOpening(opening);
	damage *= open.multiplier;
	r.opening = (open.multiplier != 1.0f) ? opening : kOpening_None;

	r.damage = std::clamp(damage, 1.0f, order.damage * open.maxScale);
	return r;
}

ServeResult JudgeDish(const Order& order, const FoodData& dish, CookQuality quality, int opening)
{
	ServeResult r;
	r.total = TasteOf(dish);
	for (int i = 0; i < TASTE_COUNT; i++)
	{
		r.tasteOK[i] = (r.total.value[i] >= order.need.value[i]);
	}

	r.avoidOK = order.avoid < 0 || r.total.value[order.avoid] < AVOID_FROM;

	// The taste it should not have: only half the damage, but no miss
	r.met = !dish.bad && Reaches(r.total, order.need, 1.0f) && r.avoidOK;
	r.partial = !dish.bad && !r.met && Reaches(r.total, order.need, kPartialShare);
	if (!r.met && !r.partial)
	{
		return r;
	}

	const OpeningRow& open = GetOpening(opening);
	r.opening = (open.multiplier != 1.0f) ? opening : kOpening_None;
	r.perfect = (quality == kCook_Perfect);
	r.delicious = HarmonyMultiplier(dish.harmony) > 1.0f;
	r.wishOK = order.wish[0] != '\0' && HasIngredient(dish, order.wish);
	r.damage = order.damage * CookMultiplier(quality) * HarmonyMultiplier(dish.harmony) * (r.met ? 1.0f : kPartialDamage)
		* (r.wishOK ? kWishDamage : 1.0f) * open.multiplier;
	return r;
}

string DishMessage(const Order& order, const FoodData& dish, const ServeResult& result, const bool known[TASTE_COUNT])
{
	char buf[256];
	if (result.met || result.partial)
	{
		const char* how = result.met ? "Hit!" : result.avoidOK ? "Almost! Half damage:" : "It has the wrong taste too! Half damage:";
		snprintf(buf, sizeof(buf), "%s %d damage%s%s", how, (int)(result.damage + 0.5f), result.delicious ? "  Delicious!" : "", result.wishOK ? "  Just what I wished for!" : "");
		return buf;
	}
	if (dish.bad)
	{
		return "Yuck! " + dish.reason;
	}

	string text = "Missed!";
	bool hidden = false;
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (result.tasteOK[k])
		{
			continue;
		}
		if (known[k])
		{
			snprintf(buf, sizeof(buf), "  %s %d / %d", TasteName(k), result.total.value[k], order.need.value[k]);
			text += buf;
		}
		else
		{
			hidden = true;
		}
	}
	if (hidden)
	{
		text += "  A hidden taste is missing.";
	}
	return text;
}

string ServeMessage(const Order& order, const ServeResult& result, const ServeFood foods[], int count)
{
	char buf[256];

	if (count < 1)
	{
		return "Select 1 to 3 dishes first.";
	}

	if (result.met || result.partial)
	{
		snprintf(buf, sizeof(buf), "%s %d damage", result.met ? "Hit!" : "Almost! Half damage:", (int)result.damage);
		string text = buf;

		if (!result.cuisineOK)
		{
			for (int i = 0; i < count; i++)
			{
				if (foods[i].food->cuisine != order.cuisine)
				{
					snprintf(buf, sizeof(buf), "  Half damage: AI says %s is %s, not %s.",
						foods[i].food->name.c_str(), foods[i].food->cuisine.c_str(), order.cuisine);
					text += buf;
					break;
				}
			}
		}
		return text;
	}

	string text = "Missed!";
	for (int k = 0; k < TASTE_COUNT; k++)
	{
		if (!result.tasteOK[k])
		{
			snprintf(buf, sizeof(buf), "  %s %d / %d", TasteName(k),
				result.total.value[k], order.need.value[k]);
			text += buf;
		}
	}
	if (!result.ingredientOK)
	{
		snprintf(buf, sizeof(buf), "  Needs %s: AI says none of these has it.", order.ingredient);
		text += buf;
	}
	return text;
}
