/*============================================================================
Contents   :  [collider.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/23
-----------------------------------------------------------------------------

============================================================================*/
#include "collider.h"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace DirectX;

Collider Collider_Sphere(const XMFLOAT3& center, float radius)
{
	Collider c;
	c.foot = kFoot_Disc;
	c.x = center.x;
	c.z = center.z;
	c.y0 = center.y;
	c.y1 = center.y;
	c.round = radius;
	return c;
}

Collider Collider_Capsule(const XMFLOAT3& feet, float height, float radius)
{
	// Rounded by the radius. If it's shorter than it is wide, rounded by half the height
	// instead: a rounded disc. Either way it never pokes out of its height.
	const float round = std::min(radius, height * 0.5f);

	Collider c;
	c.foot = kFoot_Disc;
	c.x = feet.x;
	c.z = feet.z;
	c.radius = radius - round;
	c.y0 = feet.y + round;
	c.y1 = feet.y + height - round;
	c.round = round;
	return c;
}

Collider Collider_Cylinder(const XMFLOAT3& bottom, float radius, float height)
{
	Collider c;
	c.foot = kFoot_Disc;
	c.x = bottom.x;
	c.z = bottom.z;
	c.radius = radius;
	c.y0 = bottom.y;
	c.y1 = bottom.y + height;
	return c;
}

Collider Collider_Ring(float x, float z, float inner, float outer, float y0, float y1, float round)
{
	Collider c;
	c.foot = kFoot_Ring;
	c.x = x;
	c.z = z;
	c.inner = inner;
	c.radius = outer;
	c.y0 = y0;
	c.y1 = y1;
	c.round = round;
	return c;
}

Collider Collider_Box(const XMFLOAT3& center, float half_x, float half_y, float half_z)
{
	Collider c;
	c.foot = kFoot_Rect;
	c.x = center.x;
	c.z = center.z;
	c.halfX = half_x;
	c.halfZ = half_z;
	c.y0 = center.y - half_y;
	c.y1 = center.y + half_y;
	return c;
}

// Gap between a disc and another footprint, on the ground (0 = they overlap)
static float DiscGap(const Collider& disc, const Collider& other)
{
	const float dx = disc.x - other.x;
	const float dz = disc.z - other.z;

	switch (other.foot)
	{
	case kFoot_Disc:
		return std::max(sqrtf(dx * dx + dz * dz) - disc.radius - other.radius, 0.0f);

	case kFoot_Ring:
	{
		// Inside the hole or outside the outer edge
		const float d = sqrtf(dx * dx + dz * dz);
		const float point = std::max({ other.inner - d, d - other.radius, 0.0f });
		return std::max(point - disc.radius, 0.0f);
	}

	case kFoot_Rect:
	{
		// How far the disc's centre sticks out of the rectangle, on each axis
		const float ex = std::max(fabsf(dx) - other.halfX, 0.0f);
		const float ez = std::max(fabsf(dz) - other.halfZ, 0.0f);
		return std::max(sqrtf(ex * ex + ez * ez) - disc.radius, 0.0f);
	}
	}
	return 0.0f;
}

static float GroundGap(const Collider& a, const Collider& b)
{
	if (a.foot == kFoot_Disc)
	{
		return DiscGap(a, b);
	}
	if (b.foot == kFoot_Disc)
	{
		return DiscGap(b, a);
	}
	if (a.foot == kFoot_Rect && b.foot == kFoot_Rect)
	{
		const float ex = std::max(fabsf(a.x - b.x) - a.halfX - b.halfX, 0.0f);
		const float ez = std::max(fabsf(a.z - b.z) - a.halfZ - b.halfZ, 0.0f);
		return sqrtf(ex * ex + ez * ez);
	}

	// Ring vs ring and ring vs rect never happen in this game
	assert(false && "Collider: this pair of footprints is not supported");
	return 1e9f;
}

static float HeightGap(const Collider& a, const Collider& b)
{
	return std::max({ a.y0 - b.y1, b.y0 - a.y1, 0.0f });
}

bool Collider_Overlap(const Collider& a, const Collider& b)
{
	const float ground = GroundGap(a, b);
	const float height = HeightGap(a, b);
	const float reach = a.round + b.round;
	return ground * ground + height * height <= reach * reach;
}

bool Collider_Overlap(const Collider& a, const ColliderSet& b)
{
	for (int i = 0; i < b.count; i++)
	{
		if (Collider_Overlap(a, b.part[i]))
		{
			return true;
		}
	}
	return false;
}
