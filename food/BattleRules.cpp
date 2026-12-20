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
    // sweet salty sour spicy   ingredient   cuisine             seconds damage attack
	{ {  0,   0,    0,   3 },   "",          "",                 90.0f, 10.0f, 1.0f },
    { {  5,   0,    0,   0 },   "",          "",                 60.0f, 10.0f, 1.0f },
    { {  0,   5,    5,   0 },   "",          "",                 60.0f, 10.0f, 1.0f },
    { {  0,   0,    0,   7 },   "",          "",                 60.0f, 10.0f, 1.0f },
    { {  0,   8,    0,   0 },   "noodles",   "",                 60.0f, 10.0f, 1.0f },
    { { 10,   0,    3,   0 },   "",          "",                 60.0f, 10.0f, 1.0f },
    { {  0,   0,    0,   7 },   "",          "chinese",          60.0f, 15.0f, 1.0f },
    { {  8,   0,    0,   0 },   "",          "japanese",         60.0f, 15.0f, 1.0f },
    { {  0,   0,    0,  12 },   "seafood",   "southeast_asian",  70.0f, 15.0f, 1.0f },
    { {  0,   5,    5,   5 },   "garlic",    "",                 90.0f, 15.0f, 1.0f },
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

    for(int i = 0; i < count; i++)
    {
        Taste t = TasteOf(*foods[i]);
        for(int j = 0; j < TASTE_COUNT; j++)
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
