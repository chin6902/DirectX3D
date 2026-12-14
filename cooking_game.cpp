/*============================================================================
Contents   :  [cooking_game.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/14
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>
#include <iterator>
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

// A gas stove seen from above at an angle: the steel plate and the burner.
static void DrawStove(float x, float y, float rx)
{
	Canvas_Ellipse(x, y + 6.0f, rx + 14.0f, (rx + 14.0f) * SQUASH + 6.0f, { 40, 40, 44 });		// its front edge
	Canvas_Ellipse(x, y, rx + 14.0f, (rx + 14.0f) * SQUASH, { 70, 70, 76 });
	Canvas_EllipseRing(x, y, rx * 0.55f, rx * 0.55f * SQUASH, { 30, 30, 34 }, 4.0f);
	Canvas_Ellipse(x, y, rx * 0.2f, rx * 0.2f * SQUASH, { 30, 30, 34 });
}

// Flames on a ring round the burner, flickering with `time`. Draw them BEFORE the pan or pot:
// it covers their tips, so they always stay under it.
static void DrawFlames(float x, float y, float rx, float time)
{
	const int COUNT = 12;
	for (int pass = 0; pass < 2; pass++)		// the back half first, then the front half
	{
		for (int i = 0; i < COUNT; i++)
		{
			const float a = i * 2.0f * PI / COUNT;
			const bool front = sinf(a) > 0.0f;		// y grows downwards: sin > 0 is nearer to us
			if (front != (pass == 1)) continue;

			const float fx = x + cosf(a) * rx;
			const float fy = y + sinf(a) * rx * SQUASH;
			const float h = 20.0f + 7.0f * sinf(time * 13.0f + i * 2.1f);		// flicker
			Canvas_Ellipse(fx, fy - h * 0.5f, 7.0f, h * 0.5f + 2.0f, { 255, 120, 30, 230 });
			Canvas_Ellipse(fx, fy - h * 0.35f, 3.5f, h * 0.3f + 1.0f, { 255, 225, 110, 240 });
		}
	}
}

// ============================================================
// Main: pan flip (fry). Flick up when golden, catch it in the pan.
// ============================================================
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
	static constexpr float STOVE_X = 200.0f, STOVE_Y = PAN_Y + 32.0f;		// a gap under the pan for the flames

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
	float m_Time = 0.0f;			// only for the flames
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
		m_Time += dt;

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

		m_FoodX += m_VX * dt;
		m_FoodY += m_VY * dt;
		m_VY += GRAVITY * dt;
		m_Angle += m_Spin * dt;
		if (m_FoodX < 30.0f || m_FoodX > 370.0f)
		{
			m_VX = -m_VX;
			m_FoodX = std::clamp(m_FoodX, 30.0f, 370.0f);
		}

		// Landing: caught or dropped?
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
				m_FoodY = PANEL_H + 40.0f;
				m_Last = "Dropped!";
			}
		}
	}

	void Draw() const override
	{
		// Heat colour: pale -> golden -> burnt
		const float h = m_Heat;
		CanvasColor food = { 235, 220, 170 };
		if (h > 0.45f) food = { 230, 180, 90 };
		if (h > 0.7f)  food = { 210, 140, 50 };
		if (h > 1.0f)  food = { 120, 70, 30 };

		// The stove stays in the middle; the pan moves over it.
		const float panR = PAN_HALF + 10.0f;
		DrawStove(STOVE_X, STOVE_Y, panR - 8.0f);
		DrawFlames(STOVE_X, STOVE_Y, panR * 0.75f, m_Time);
		Canvas_Shadow(m_PanX, PAN_Y + 26.0f, panR + 8.0f, 0.0f);
		Canvas_Line(m_PanX + panR - 6.0f, PAN_Y + 4.0f, m_PanX + panR + 36.0f, PAN_Y - 14.0f, { 90, 60, 40 }, 10.0f);
		Canvas_Cylinder(m_PanX, PAN_Y, panR, 14.0f, kDark, { 85, 85, 92 });
		Canvas_Ellipse(m_PanX, PAN_Y + 2.0f, panR - 8.0f, (panR - 8.0f) * SQUASH, { 38, 38, 42 });

		if (m_DropTimer <= 0.0f)		// not while it lies on the floor
		{
			const float height = (PAN_Y - FOOD_H * 0.5f) - m_FoodY;
			const float y = PAN_Y - height;
			const float size = 1.0f + height / 700.0f;
			const float rx = FOOD_W * 0.5f * size;

			// Flipping around the left-right axis: flat at 0, edge-on at 90 degrees, the other side at 180.
			const float face = SQUASH * cosf(m_Angle) + 0.9f * sinf(m_Angle);
			const CanvasColor side = (face >= 0.0f) ? food : CanvasColor{ 235, 220, 170 };

			if (height > 1.0f)
			{
				Canvas_Shadow(m_FoodX, PAN_Y + 2.0f, 26.0f, height);
			}
			Canvas_Ellipse(m_FoodX, y + 6.0f * size, rx, std::max(fabsf(face) * rx, 3.0f), Shade(side, 0.7f));
			Canvas_Ellipse(m_FoodX, y, rx, std::max(fabsf(face) * rx, 2.0f), side);
		}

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

// ============================================================
// Main: strainer (boil). Shake left and right, not too hard.
// ============================================================
class StrainerShake : public CookingGame
{
	static constexpr float Y = 230.0f;
	static constexpr float MIN_SWING = 50.0f;
	static constexpr float TURN_BACK = 8.0f;
	static constexpr float TOO_FAST = 3000.0f;
	static constexpr int   MAX_DROPS = 24;

	struct Drop { float x, y, vx, vy; bool live; };

	int   m_Needed;
	int   m_Shakes = 0;
	int   m_Spills = 0;
	float m_X = 200.0f;
	int   m_Dir = 0;
	float m_TurnX = 200.0f;
	float m_Extreme = 200.0f;
	float m_SpillCooldown = 0.0f;
	Drop  m_Drops[MAX_DROPS] = {};
	const char* m_Last = "";

	// Only for drawing
	float m_Time = 0.0f;
	float m_Bounce = 0.0f;
	float m_Tilt = 0.0f;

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
			m_Bounce = 0.15f;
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
		m_Time += dt;
		m_Bounce -= dt;
		m_Tilt = std::clamp(in.vx / 4000.0f, -0.25f, 0.25f);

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
			m_Dir = 0;
			return;
		}

		if (fabsf(in.vx) > TOO_FAST && m_SpillCooldown <= 0.0f)
		{
			m_Spills++;
			m_SpillCooldown = 0.5f;
			m_Last = "Too hard! Noodles flew out";
		}

		// A turn: the mouse comes back TURN_BACK from the furthest point of the swing.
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
		// Sink
		const float sinkTop[8] = { 40.0f, 286.0f, 360.0f, 286.0f, 384.0f, 392.0f, 16.0f, 392.0f };
		const float sinkIn[8] = { 58.0f, 294.0f, 342.0f, 294.0f, 362.0f, 384.0f, 38.0f, 384.0f };
		Canvas_Quad(sinkTop, { 185, 190, 198 });
		Canvas_Quad(sinkIn, { 120, 126, 136 });
		Canvas_Box(200.0f, 300.0f, 284.0f, 12.0f, 0.0f, { 95, 100, 110 });
		Canvas_Ellipse(200.0f, 350.0f, 22.0f, 22.0f * SQUASH, { 70, 74, 82 });
		Canvas_Ellipse(200.0f, 350.0f, 12.0f, 12.0f * SQUASH, { 40, 42, 48 });

		// Strainer: handle, mesh, the noodles inside, then the rim
		const float rx = 72.0f, depth = 60.0f;
		const float lift = (m_Bounce > 0.0f) ? 6.0f : 0.0f;
		const float tiltY = m_Tilt * rx;

		Canvas_Line(m_X + rx - 6.0f, Y - tiltY, m_X + rx + 40.0f, Y - 14.0f - tiltY * 1.5f, { 170, 170, 178 }, 6.0f);
		Canvas_Line(m_X + rx + 40.0f, Y - 14.0f - tiltY * 1.5f, m_X + rx + 64.0f, Y - 22.0f - tiltY * 1.8f, { 110, 70, 40 }, 11.0f);

		Canvas_HalfEllipse(m_X, Y, rx, depth, { 150, 150, 160, 200 });
		for (float dy = 10.0f; dy < depth; dy += 10.0f)
		{
			const float w = rx * sqrtf(1.0f - (dy / depth) * (dy / depth));
			Canvas_Line(m_X - w, Y + dy, m_X + w, Y + dy, { 95, 95, 105 }, 1.5f);
		}
		for (float dx = -rx + 12.0f; dx < rx; dx += 12.0f)
		{
			const float h = depth * sqrtf(1.0f - (dx / rx) * (dx / rx));
			Canvas_Line(m_X + dx, Y, m_X + dx * 0.9f, Y + h, { 95, 95, 105 }, 1.5f);
		}

		Canvas_Ellipse(m_X, Y, rx - 3.0f, (rx - 3.0f) * SQUASH, { 70, 70, 78 });

		// Noodles: wavy strands from the back to the front, each a dark line with a light one on it
		const CanvasColor noodle = { 245, 215, 120 };
		const float nrx = rx - 10.0f, nry = nrx * SQUASH;
		const float base = Y + 3.0f - lift;
		Canvas_Ellipse(m_X, base, nrx, nry, Shade(noodle, 0.65f));
		for (int i = 0; i < 8; i++)
		{
			const float dy = -nry + 5.0f + i * (2.0f * nry - 8.0f) / 7.0f;
			const float k = dy / nry;
			const float w = nrx * sqrtf(std::max(1.0f - k * k, 0.0f)) - 4.0f;
			const float y0 = base + dy - 3.0f * (1.0f - k * k);
			const float wave = i * 1.7f + m_X * 0.05f;							// wobbles when you move it
			const CanvasColor light = (i % 2 == 0) ? noodle : Shade(noodle, 1.08f);

			float px = m_X - w, py = y0 + sinf(wave) * 3.0f;
			for (float x = -w + 6.0f; x <= w; x += 6.0f)
			{
				const float ny = y0 + sinf((x + w) * 0.14f + wave) * 3.0f;
				Canvas_Line(px, py, m_X + x, ny, Shade(noodle, 0.75f), 5.0f);
				Canvas_Line(px, py, m_X + x, ny, light, 3.0f);
				px = m_X + x;
				py = ny;
			}
		}

		Canvas_EllipseRing(m_X, Y, rx, rx * SQUASH, { 215, 215, 225 }, 4.0f);

		// Two strands hanging over the rim
		for (int i = 0; i < 2; i++)
		{
			const float sx = m_X + (i == 0 ? -34.0f : 22.0f);
			const float sy = Y + rx * SQUASH * 0.85f;
			const float swing = m_Tilt * 40.0f;
			Canvas_Line(sx, sy - 6.0f, sx + 3.0f, sy + 10.0f, Shade(noodle, 0.75f), 5.0f);
			Canvas_Line(sx + 3.0f, sy + 10.0f, sx - 2.0f + swing, sy + 26.0f, Shade(noodle, 0.75f), 5.0f);
			Canvas_Line(sx, sy - 6.0f, sx + 3.0f, sy + 10.0f, noodle, 3.0f);
			Canvas_Line(sx + 3.0f, sy + 10.0f, sx - 2.0f + swing, sy + 26.0f, noodle, 3.0f);
		}

		// Steam
		for (int i = 0; i < 3; i++)
		{
			const float t = fmodf(m_Time * 0.6f + i * 0.33f, 1.0f);		// 0..1, repeating
			Canvas_Circle(m_X - 20.0f + i * 20.0f + sinf(t * 6.0f + i) * 6.0f, Y - 30.0f - t * 70.0f, 8.0f + t * 10.0f,
				{ 255, 255, 255, (unsigned char)(70 * (1.0f - t)) });
		}

		for (const Drop& d : m_Drops)
		{
			if (d.live) Canvas_Ellipse(d.x, d.y, 3.0f, 5.0f, kBlue);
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

// ============================================================
// Main: stir the pot (stew, boil, bake). Circles, not too fast.
// ============================================================
class PotStir : public CookingGame
{
	static constexpr float CX = 200.0f, CY = 215.0f;
	static constexpr float POT_DEPTH = 90.0f;
	static constexpr float RADIUS = 120.0f;
	static constexpr float ZONE_MIN = 30.0f;
	static constexpr float ZONE_MAX = 170.0f;
	static constexpr float MAX_SPEED = 4.0f * PI;

	float m_Needed;
	float m_Total = 0.0f;
	float m_PrevAngle = 0.0f;
	bool  m_HasPrev = false;
	int   m_Splashes = 0;
	float m_SplashTimer = 0.0f;
	float m_LadleAngle = 0.0f;
	float m_Time = 0.0f;			// only for the flames
	const char* m_Last = "";

public:
	explicit PotStir(bool signature) : m_Needed(signature ? 4.0f : 3.0f) {}

	void Update(float dt, const CookingInput& in) override
	{
		m_SplashTimer -= dt;
		m_Time += dt;

		// The pot is drawn squashed: un-squash the mouse, so a circle round the ellipse counts as a circle.
		const float dx = in.x - CX, dy = (in.y - CY) / SQUASH;
		const float dist = sqrtf(dx * dx + dy * dy);
		if (!in.down || dist < ZONE_MIN || dist > ZONE_MAX || dt <= 0.0f)
		{
			m_HasPrev = false;
			return;
		}

		const float angle = atan2f(dy, dx);
		m_LadleAngle = angle;
		if (m_HasPrev)
		{
			// The change, the short way round (-PI..PI)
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
		// Handles first: the pot covers their inner half
		const CanvasColor soup = { 150, 90, 40 };
		const CanvasColor steel = { 120, 120, 130 };
		const float rim = CY - 10.0f;
		const float potR = RADIUS + 14.0f;
		const float stoveY = rim + POT_DEPTH + 28.0f;		// a gap under the pot for the flames
		DrawStove(CX, stoveY, potR - 4.0f);
		DrawFlames(CX, stoveY, potR * 0.75f, m_Time);
		Canvas_Box(CX - potR - 6.0f, rim + 18.0f, 26.0f, 12.0f, 0.0f, Shade(steel, 0.7f));
		Canvas_Box(CX + potR + 6.0f, rim + 18.0f, 26.0f, 12.0f, 0.0f, Shade(steel, 0.7f));
		Canvas_Cylinder(CX, rim, potR, POT_DEPTH, steel, { 190, 190, 200 });
		Canvas_Ellipse(CX - potR * 0.6f, rim + POT_DEPTH * 0.55f, 5.0f, POT_DEPTH * 0.38f, Shade(steel, 1.2f));
		Canvas_Ellipse(CX, rim + 2.0f, RADIUS + 4.0f, (RADIUS + 4.0f) * SQUASH, { 105, 105, 115 });
		Canvas_Ellipse(CX, CY, RADIUS, RADIUS * SQUASH, soup);

		for (int i = 0; i < 3; i++)
		{
			const float a = m_Total + i * 2.0f * PI / 3.0f;
			Canvas_Ellipse(CX + cosf(a) * 60.0f, CY + sinf(a) * 60.0f * SQUASH, 12.0f, 12.0f * SQUASH, Shade(soup, 1.3f));
		}

		const float tipX = CX + cosf(m_LadleAngle) * 85.0f;
		const float tipY = CY + sinf(m_LadleAngle) * 85.0f * SQUASH;
		Canvas_Line(tipX, tipY, tipX + 24.0f, tipY - 100.0f, { 210, 190, 150 }, 7.0f);
		Canvas_Ellipse(tipX, tipY, 18.0f, 18.0f * SQUASH, { 120, 110, 95 });

		if (m_SplashTimer > 0.0f)
		{
			Canvas_EllipseRing(CX, CY, RADIUS + 26.0f, (RADIUS + 26.0f) * SQUASH, kRed, 4.0f);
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

// ============================================================
// Main: season (grill, raw). Each quick down-stroke is one shake; too hard is too salty.
// ============================================================
class SeasonShake : public CookingGame
{
	static constexpr float DOWN_SPEED = 700.0f;
	static constexpr float TOO_HARD = 3500.0f;
	static constexpr int   MAX_GRAINS = 30;

	struct Grain { float x, y, vy; bool live; };

	int   m_Needed;
	int   m_Shakes = 0;
	int   m_TooSalty = 0;
	bool  m_InStroke = false;	// counted this down-stroke already; wait for the mouse to go up
	float m_X = 200.0f, m_Y = 140.0f;
	float m_Tilt = 0.0f;
	Grain m_Grains[MAX_GRAINS] = {};
	const char* m_Last = "";

	void Sprinkle()
	{
		int made = 0;
		for (Grain& g : m_Grains)
		{
			if (!g.live && made < 5)
			{
				g = { m_X + RandomRange(-12.0f, 12.0f), m_Y + 40.0f, RandomRange(150.0f, 300.0f), true };
				made++;
			}
		}
	}

public:
	explicit SeasonShake(bool signature) : m_Needed(signature ? 6 : 4) {}

	void Update(float dt, const CookingInput& in) override
	{
		m_X = std::clamp(in.x, 80.0f, 320.0f);
		m_Y = std::clamp(in.y, 90.0f, 220.0f);
		m_Tilt = std::clamp(in.vy / 3000.0f, -0.6f, 0.6f);

		for (Grain& g : m_Grains)
		{
			if (!g.live) continue;
			g.y += g.vy * dt;
			g.vy += 600.0f * dt;
			if (g.y > 330.0f) g.live = false;
		}

		if (!in.down)
		{
			m_InStroke = false;
			return;
		}
		if (!m_InStroke && in.vy > DOWN_SPEED)
		{
			m_InStroke = true;
			m_Shakes++;
			Sprinkle();
			m_Last = "Shake!";
			if (in.vy > TOO_HARD)
			{
				m_TooSalty++;
				m_Last = "Too salty!";
			}
		}
		else if (m_InStroke && in.vy < 0.0f)
		{
			m_InStroke = false;
		}
	}

	void Draw() const override
	{
		Canvas_Ellipse(200.0f, 338.0f, 140.0f, 140.0f * SQUASH, { 225, 225, 232 });
		Canvas_Ellipse(200.0f, 336.0f, 112.0f, 112.0f * SQUASH, { 205, 205, 214 });
		Canvas_Ellipse(200.0f, 333.0f, 82.0f, 82.0f * SQUASH, { 225, 205, 150 });
		Canvas_Ellipse(196.0f, 328.0f, 60.0f, 60.0f * SQUASH, { 240, 222, 175 });

		for (const Grain& g : m_Grains)
		{
			if (g.live) Canvas_Circle(g.x, g.y, 3.0f, kWhite);
		}

		// Upside down: the cap points at the food.
		// A point (0, d) on the tilted shaker is at (m_X - d*sin, m_Y + d*cos).
		Canvas_Shadow(m_X, 338.0f, 22.0f, 338.0f - (m_Y + 44.0f));
		const CanvasColor body = { 200, 200, 210 };
		const float c = cosf(m_Tilt), s = sinf(m_Tilt);
		Canvas_Ellipse(m_X - 45.0f * s, m_Y + 45.0f * c, 15.0f, 6.0f, Shade(kGrey, 0.8f), m_Tilt);
		Canvas_Box(m_X - 38.0f * s, m_Y + 38.0f * c, 30.0f, 14.0f, m_Tilt, kGrey);
		Canvas_Box(m_X, m_Y, 34.0f, 64.0f, m_Tilt, body);
		Canvas_Box(m_X - 9.0f * c, m_Y - 9.0f * s, 6.0f, 60.0f, m_Tilt, Shade(body, 1.2f));
		Canvas_Ellipse(m_X + 32.0f * s, m_Y - 32.0f * c, 17.0f, 7.0f, Shade(body, 1.15f), m_Tilt);

		char shakes[32];
		snprintf(shakes, sizeof(shakes), "Shakes %d / %d", m_Shakes, m_Needed);
		Canvas_Text(20.0f, 60.0f, shakes, kWhite);
		Canvas_Text(20.0f, 90.0f, m_Last, m_TooSalty > 0 ? kRed : kGold);
	}

	bool IsDone() const override { return m_Shakes >= m_Needed; }
	float GetScore() const override { return Clamp01(1.0f - 0.25f * m_TooSalty); }
	const char* GetName() const override { return "Season"; }
	const char* GetHint() const override { return "Hold the button and shake down"; }
};

// ============================================================
// The factory: main minigames by cooking method
// ============================================================

// One maker function per minigame.
using MakeGame = std::unique_ptr<CookingGame>(*)(const FoodData& food);

static bool IsSignature(const FoodData& food)
{
	return food.kind == "signature";
}

static std::unique_ptr<CookingGame> MakePan(const FoodData& food) { return std::make_unique<PanFlip>(IsSignature(food)); }
static std::unique_ptr<CookingGame> MakeStrainer(const FoodData& food) { return std::make_unique<StrainerShake>(IsSignature(food)); }
static std::unique_ptr<CookingGame> MakeStir(const FoodData& food) { return std::make_unique<PotStir>(IsSignature(food)); }
static std::unique_ptr<CookingGame> MakeSeason(const FoodData& food) { return std::make_unique<SeasonShake>(IsSignature(food)); }

// bake (the pot: mixing the batter) and raw (season) borrow a minigame until they get their own.
struct MethodGames
{
	const char* method;
	MakeGame    games[2];
	int         count;
};

static const MethodGames kMethodGames[] =
{
	{ "fry",{ MakePan },                1 },
	{ "boil",{ MakeStrainer },			1 },
	{ "stew",{ MakeStir },              1 },
	{ "grill",{ MakeSeason },			1 },
	{ "bake",{ MakeStir },              1 },
	{ "raw",{ MakeSeason },             1 },
};

// A random maker, but not `last` again when there is another choice.
static MakeGame PickRandom(const MakeGame* list, int count, MakeGame last)
{
	std::uniform_int_distribution<int> range(0, count - 1);
	int i = range(g_Random);
	if (count > 1 && list[i] == last)
	{
		i = (i + 1) % count;
	}
	return list[i];
}

static MakeGame g_Last = nullptr;

std::unique_ptr<CookingGame> CookingGame_CreateFor(const FoodData& food)
{
	for (const MethodGames& row : kMethodGames)
	{
		if (food.cookMethod == row.method)
		{
			g_Last = PickRandom(row.games, row.count, g_Last);
			return g_Last(food);
		}
	}
	return MakePan(food);		// not reached: SanitizeFood keeps cookMethod in the list
}
