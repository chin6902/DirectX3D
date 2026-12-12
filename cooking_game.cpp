/*============================================================================
Contents   :  [cooking_game.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/10
-----------------------------------------------------------------------------

============================================================================*/
#include <random>
#include "cooking_game.h"
#include "cooking_canvas.h"
#include "FoodData.h"

static std::mt19937 g_Random{ std::random_device{}() };

static float RandomRange(float lo, float hi)
{
	std::uniform_real_distribution<float> dist(lo, hi);
	return dist(g_Random);
}

static float Clamp01(float v)
{
	return std::clamp(v, 0.0f, 1.0f);
}

static constexpr float PI = 3.14159265f;

static const CanvasColor kWhite = { 240, 240, 240 };
static const CanvasColor kGrey = { 120, 120, 120 };
static const CanvasColor kDark = { 50, 50, 55 };
static const CanvasColor kGold = { 255, 210, 80 };
static const CanvasColor kGreen = { 110, 210, 110 };
static const CanvasColor kRed = { 230, 90, 70 };
static const CanvasColor kBlue = { 120, 180, 255 };

class ChopPrep : public CookingGame
{
	static constexpr float KNIFE_X   = 200.0f;
	static constexpr float VEG_Y     = 200.0f;
	static constexpr float SPEED     = 140.0f;
	static constexpr float GAP	     = 70.0f;
	static constexpr float PERFECT   = 6.0f;
	static constexpr float GOOD      = 16.0f;
	static constexpr int   MIN_CHOPS = 2;

	float m_Offset = 0.0f;
	float m_Points = 0.0f;
	float m_KnifeTimer = 0.0f;
	int m_Chops = 0;
	const char* m_Last = "";

	float DistanceToLine() const
	{
		const float phase = fmodf(m_Offset, GAP);
		return std::min(phase, GAP - phase);
	}

public:
	void Update(float dt, const CookingInput& input) override
	{
		m_Offset += SPEED * dt;
		m_KnifeTimer -= dt;
		if (input.pressed)
		{
			const float d = DistanceToLine();
			float points = 0.15f;
			m_Last = "Uneven";
			if (d <= PERFECT)
			{
				points = 1.0f;
				m_Last = "Perfect!";
			}
			else if (d <= GOOD)
			{
				points = 0.5f;
				m_Last = "Good";
			}
			m_Points += points;
			m_Chops++;
			m_KnifeTimer = 0.12f;
		}
	};

	void Draw() const override
	{
		// vegetable
		Canvas_Box(200.0f, VEG_Y, 380.0f, 44.0f, 0.0f, { 240, 140, 50 });
		const float phase = fmodf(m_Offset, GAP);
		for (float x = KNIFE_X - phase - GAP * 3; x < 400.0f; x += GAP)
		{
			if (x > 10.0f && x < 390.0f)
			{
				Canvas_Line(x, VEG_Y - 22.0f, x, VEG_Y + 22.0f, { 150, 70, 20 }, 2.0f);
			}
		}
		// knife
		const float bladeBottom = (m_KnifeTimer > 0.0f) ? VEG_Y + 24.0f : VEG_Y - 34.0f;
		Canvas_Box(KNIFE_X, bladeBottom - 40.0f, 10.0f, 80.0f, 0.0f, kWhite);
		Canvas_Box(KNIFE_X, bladeBottom - 92.0f, 18.0f, 30.0f, 0.0f, { 110, 70, 40 });
		Canvas_Text(20.0f, 320.0f, m_Last, kGold);
	}

	bool IsDone() const override { return m_Chops >= MIN_CHOPS; }
	float GetScore() const override { return m_Chops > 0 ? m_Points / m_Chops : 0.0f; }
	const char* GetName() const override { return "Prep: chop"; }
	const char* GetHint() const override { return "Click when a line is under the knife"; }
};

class PanFlip : public CookingGame
{
	static constexpr float PAN_Y = 330.0f;	
	static constexpr float PAN_HALF = 60.0f;	
	static constexpr float FOOD_W = 56.0f;
	static constexpr float FOOD_H = 22.0f;
	static constexpr float GRAVITY = 1800.0f;
	static constexpr float FLICK_MIN = 900.0f;	
	static constexpr float HEAT_RATE = 0.7f;		
	static constexpr float DROP_DELAY = 0.5f;

	int   m_Needed;
	int   m_Flips = 0;
	float m_Points = 0.0f;
	float m_PanX = 200.0f;
	float m_FoodX = 200.0f, m_FoodY = PAN_Y - FOOD_H * 0.5f;
	float m_VX = 0.0f, m_VY = 0.0f, m_Angle = 0.0f, m_Spin = 0.0f;
	float m_Heat = 0.0f;			
	float m_TossScore = 0.0f;		
	bool  m_InAir = false;
	float m_DropTimer = 0.0f;		
	const char* m_Last = "";

	static float HeatScore(float heat)
	{
		if (heat >= 0.7f && heat <= 1.0f)  return 1.0f;
		if (heat >= 0.45f && heat <= 1.2f) return 0.6f;
		return 0.25f;
	}

public:
	explicit PanFlip(bool signature) : m_Needed(signature ? 3 : 2) {}

	void Update(float dt, const CookingInput& in) override
	{
		m_PanX = std::clamp(in.x, 70.0f, 330.0f);		

		if (m_DropTimer > 0.0f)
		{
			m_DropTimer -= dt;
			if (m_DropTimer <= 0.0f)
			{
				m_FoodY = PAN_Y - FOOD_H * 0.5f;		
				m_Angle = 0.0f;
			}
			return;
		}

		if (!m_InAir)
		{
			m_FoodX = m_PanX;
			m_Heat = std::min(m_Heat + HEAT_RATE * dt, 1.5f);

			if (in.down && in.vy < -FLICK_MIN && m_Flips < m_Needed)
			{
				m_InAir = true;
				m_TossScore = HeatScore(m_Heat);
				m_VY = -std::clamp(-in.vy * 0.9f, 800.0f, 1050.0f);	
				m_VX = RandomRange(-140.0f, 140.0f);		
				m_Spin = RandomRange(8.0f, 12.0f);
			}
			return;
		}

		// In the air.
		m_FoodX += m_VX * dt;
		m_FoodY += m_VY * dt;
		m_VY += GRAVITY * dt;
		m_Angle += m_Spin * dt;
		if (m_FoodX < 30.0f || m_FoodX > 370.0f)
		{
			m_VX = -m_VX;										
			m_FoodX = std::clamp(m_FoodX, 30.0f, 370.0f);
		}

		//caught or dropped?
		if (m_VY > 0.0f && m_FoodY >= PAN_Y - FOOD_H * 0.5f)
		{
			m_InAir = false;
			m_Flips++;
			m_Heat = 0.0f;
			if (fabsf(m_FoodX - m_PanX) <= PAN_HALF)
			{
				m_Points += m_TossScore;
				m_FoodY = PAN_Y - FOOD_H * 0.5f;
				m_Angle = 0.0f;
				m_Last = (m_TossScore >= 1.0f) ? "Perfect toss!" : "Caught!";
			}
			else
			{
				m_DropTimer = DROP_DELAY;
				m_FoodY = PANEL_H + 40.0f;					// fell off the panel
				m_Last = "Dropped!";
			}
		}
	}

	void Draw() const override
	{
		// Heat colour: pale -> golden -> dark.
		const float h = m_Heat;
		CanvasColor food = { 235, 220, 170 };
		if (h > 0.45f) food = { 230, 180, 90 };
		if (h > 0.7f)  food = { 210, 140, 50 };
		if (h > 1.0f)  food = { 120, 70, 30 };

		Canvas_Box(m_FoodX, m_FoodY, FOOD_W, FOOD_H, m_Angle, food);
		// The pan, seen from the side, and its handle.
		Canvas_Box(m_PanX, PAN_Y + 8.0f, PAN_HALF * 2.0f + 20.0f, 16.0f, 0.0f, kDark);
		Canvas_Box(m_PanX + PAN_HALF + 50.0f, PAN_Y + 4.0f, 70.0f, 10.0f, -0.15f, { 90, 60, 40 });

		Canvas_Text(20.0f, 60.0f, "Heat", kWhite);
		Canvas_Bar(70.0f, 62.0f, 200.0f, 12.0f, m_Heat / 1.5f, (h >= 0.7f && h <= 1.0f) ? kGold : (h > 1.0f ? kRed : kGrey));
		Canvas_Line(70.0f + 200.0f * 0.7f / 1.5f, 58.0f, 70.0f + 200.0f * 0.7f / 1.5f, 78.0f, kGold, 2.0f);
		Canvas_Line(70.0f + 200.0f * 1.0f / 1.5f, 58.0f, 70.0f + 200.0f * 1.0f / 1.5f, 78.0f, kGold, 2.0f);

		char flips[32];
		snprintf(flips, sizeof(flips), "Flips %d / %d", m_Flips, m_Needed);
		Canvas_Text(290.0f, 60.0f, flips, kWhite);
		Canvas_Text(20.0f, 90.0f, m_Last, kGold);
	}

	bool IsDone() const override { return m_Flips >= m_Needed && !m_InAir && m_DropTimer <= 0.0f; }
	float GetScore() const override { return m_Points / m_Needed; }
	const char* GetName() const override { return "Pan flip"; }
	const char* GetHint() const override { return "Hold the button, flick UP when golden, then catch it"; }
};

class StrainerShake : public CookingGame
{
	static constexpr float Y = 230.0f;
	static constexpr float MIN_SWING = 50.0f;		// distance between two turns that counts
	static constexpr float TURN_BACK = 8.0f;		// how far back before it counts as a turn
	static constexpr float TOO_FAST = 3000.0f;	// mouse speed that spills noodles
	static constexpr int   MAX_DROPS = 24;

	struct Drop { float x, y, vx, vy; bool live; };

	int   m_Needed;
	int   m_Shakes = 0;
	int   m_Spills = 0;
	float m_X = 200.0f;
	int   m_Dir = 0;				// +1 moving right, -1 left, 0 not started
	float m_TurnX = 200.0f;			// where the last turn happened
	float m_Extreme = 200.0f;		// furthest point of this swing
	float m_SpillCooldown = 0.0f;
	Drop  m_Drops[MAX_DROPS] = {};
	const char* m_Last = "";

	void SpawnDrops()
	{
		int made = 0;
		for (Drop& d : m_Drops)
		{
			if (!d.live && made < 4)
			{
				d = { m_X + RandomRange(-40.0f, 40.0f), Y + 30.0f, RandomRange(-150.0f, 150.0f), RandomRange(-200.0f, 0.0f), true };
				made++;
			}
		}
	}

	void OnTurn()
	{
		if (fabsf(m_Extreme - m_TurnX) >= MIN_SWING)
		{
			m_Shakes++;
			SpawnDrops();
			m_Last = "Shake!";
		}
		m_TurnX = m_Extreme;
		m_Dir = -m_Dir;
	}

public:
	explicit StrainerShake(bool signature) : m_Needed(signature ? 8 : 6) {}

	void Update(float dt, const CookingInput& in) override
	{
		m_X = std::clamp(in.x, 90.0f, 310.0f);
		m_SpillCooldown -= dt;

		for (Drop& d : m_Drops)
		{
			if (!d.live) continue;
			d.x += d.vx * dt;
			d.y += d.vy * dt;
			d.vy += 900.0f * dt;
			if (d.y > PANEL_H) d.live = false;
		}

		if (!in.down)
		{
			m_Dir = 0;		// let go: the next swing starts fresh
			return;
		}

		if (fabsf(in.vx) > TOO_FAST && m_SpillCooldown <= 0.0f)
		{
			m_Spills++;
			m_SpillCooldown = 0.5f;
			m_Last = "Too hard! Noodles flew out";
		}

		// Count turns: follow the swing to its furthest point, and when the
		// mouse comes back by TURN_BACK, that was a turn.
		if (m_Dir == 0)
		{
			if (fabsf(in.vx) > 50.0f)
			{
				m_Dir = (in.vx > 0.0f) ? 1 : -1;
				m_TurnX = m_Extreme = m_X;
			}
			return;
		}
		if (m_Dir > 0)
		{
			m_Extreme = std::max(m_Extreme, m_X);
			if (m_X < m_Extreme - TURN_BACK) OnTurn();
		}
		else
		{
			m_Extreme = std::min(m_Extreme, m_X);
			if (m_X > m_Extreme + TURN_BACK) OnTurn();
		}
	}

	void Draw() const override
	{
		// Noodles in a strainer, the handle to the right.
		Canvas_Circle(m_X, Y, 70.0f, { 150, 150, 160 });
		for (int i = 0; i < 4; i++)
		{
			Canvas_Line(m_X - 45.0f, Y - 25.0f + i * 15.0f, m_X + 45.0f, Y - 20.0f + i * 15.0f, { 245, 220, 130 }, 5.0f);
		}
		Canvas_Box(m_X + 105.0f, Y - 10.0f, 80.0f, 10.0f, -0.2f, { 90, 60, 40 });
		for (const Drop& d : m_Drops)
		{
			if (d.live) Canvas_Circle(d.x, d.y, 4.0f, kBlue);
		}

		Canvas_Text(20.0f, 60.0f, "Water", kWhite);
		Canvas_Bar(80.0f, 62.0f, 200.0f, 12.0f, 1.0f - (float)m_Shakes / m_Needed, kBlue);
		Canvas_Text(20.0f, 90.0f, m_Last, m_Spills > 0 && m_SpillCooldown > 0.0f ? kRed : kGold);
	}

	bool IsDone() const override { return m_Shakes >= m_Needed; }
	float GetScore() const override { return Clamp01(1.0f - 0.25f * m_Spills); }
	const char* GetName() const override { return "Strainer"; }
	const char* GetHint() const override { return "Hold the button and shake left and right"; }
};

class PotStir : public CookingGame
{
	static constexpr float CX = 200.0f, CY = 235.0f;
	static constexpr float RADIUS = 120.0f;
	static constexpr float ZONE_MIN = 30.0f;		// too close to the middle: no angle
	static constexpr float ZONE_MAX = 170.0f;
	static constexpr float MAX_SPEED = 4.0f * PI;	// radians per second (2 turns per second)

	float m_Needed;		// turns
	float m_Total = 0.0f;			// radians stirred, both directions count
	float m_PrevAngle = 0.0f;
	bool  m_HasPrev = false;
	int   m_Splashes = 0;
	float m_SplashTimer = 0.0f;
	float m_LadleAngle = 0.0f;
	const char* m_Last = "";

public:
	explicit PotStir(bool signature) : m_Needed(signature ? 4.0f : 3.0f) {}

	void Update(float dt, const CookingInput& in) override
	{
		m_SplashTimer -= dt;

		const float dx = in.x - CX, dy = in.y - CY;
		const float dist = sqrtf(dx * dx + dy * dy);
		if (!in.down || dist < ZONE_MIN || dist > ZONE_MAX || dt <= 0.0f)
		{
			m_HasPrev = false;		// lifted or left the pot: start measuring again
			return;
		}

		const float angle = atan2f(dy, dx);
		m_LadleAngle = angle;
		if (m_HasPrev)
		{
			// The change, the short way round (-PI..PI).
			float d = angle - m_PrevAngle;
			d = atan2f(sinf(d), cosf(d));
			m_Total += fabsf(d);

			if (fabsf(d) / dt > MAX_SPEED && m_SplashTimer <= 0.0f)
			{
				m_Splashes++;
				m_SplashTimer = 0.4f;
				m_Last = "Splash! Slower";
			}
		}
		m_PrevAngle = angle;
		m_HasPrev = true;
	}

	void Draw() const override
	{
		Canvas_Circle(CX, CY, RADIUS + 14.0f, kGrey);				// the pot
		Canvas_Circle(CX, CY, RADIUS, { 150, 90, 40 });				// the soup
		for (int i = 0; i < 3; i++)									// swirls turn as you stir
		{
			const float a = m_Total + i * 2.0f * PI / 3.0f;
			Canvas_Circle(CX + cosf(a) * 60.0f, CY + sinf(a) * 60.0f, 10.0f, { 190, 130, 70 });
		}
		Canvas_Line(CX, CY, CX + cosf(m_LadleAngle) * 110.0f, CY + sinf(m_LadleAngle) * 110.0f, { 210, 190, 150 }, 8.0f);
		if (m_SplashTimer > 0.0f)
		{
			Canvas_Ring(CX, CY, RADIUS + 26.0f, kRed, 4.0f);
		}

		char turns[32];
		snprintf(turns, sizeof(turns), "Turns %.1f / %.0f", m_Total / (2.0f * PI), m_Needed);
		Canvas_Text(20.0f, 60.0f, turns, kWhite);
		Canvas_Bar(170.0f, 62.0f, 200.0f, 12.0f, m_Total / (2.0f * PI) / m_Needed, kGreen);
		Canvas_Text(20.0f, 90.0f, m_Last, kRed);
	}

	bool IsDone() const override { return m_Total >= m_Needed * 2.0f * PI; }
	float GetScore() const override { return Clamp01(1.0f - 0.25f * m_Splashes); }
	const char* GetName() const override { return "Stir the pot"; }
	const char* GetHint() const override { return "Hold the button and stir in circles"; }
};

std::unique_ptr<CookingGame> CookingGame_CreatePrep()
{
	return std::make_unique<ChopPrep>();
}

std::unique_ptr<CookingGame> CookingGame_CreateFor(const FoodData& food)
{
	const bool signature = (food.kind == "signature");

	if (HasIngredient(food, "noodles"))
	{
		return std::make_unique<StrainerShake>(signature);
	}
	if (food.shape == "bowl")
	{
		return std::make_unique<PotStir>(signature);
	}
	return std::make_unique<PanFlip>(signature);
}
