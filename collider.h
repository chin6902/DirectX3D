/*============================================================================
Contents   :  [collider.h]

Author     : Chin Qing You
LastUpdate : 2026/12/23
-----------------------------------------------------------------------------

============================================================================*/
#ifndef COLLIDER_H
#define COLLIDER_H

#include <DirectXMath.h>

enum ColliderFoot
{
	kFoot_Disc,		
	kFoot_Ring,		
	kFoot_Rect,		
};

struct Collider
{
	ColliderFoot foot = kFoot_Disc;
	float x = 0.0f;			// footprint centre
	float z = 0.0f;
	float radius = 0.0f;	// disc: radius; ring: outer radius
	float inner = 0.0f;		// ring: inner radius
	float halfX = 0.0f;		// rect
	float halfZ = 0.0f;
	float y0 = 0.0f;		// the straight part: bottom
	float y1 = 0.0f;		// and top
	float round = 0.0f;		// rounding on every side
};

Collider Collider_Sphere(const DirectX::XMFLOAT3& center, float radius);
Collider Collider_Capsule(const DirectX::XMFLOAT3& feet, float height, float radius);
Collider Collider_Cylinder(const DirectX::XMFLOAT3& bottom, float radius, float height);
Collider Collider_Ring(float x, float z, float inner, float outer, float y0, float y1, float round);
Collider Collider_Box(const DirectX::XMFLOAT3& center, float half_x, float half_y, float half_z);

bool Collider_Overlap(const Collider& a, const Collider& b);


struct ColliderSet
{
	static constexpr int MAX = 4;
	Collider part[MAX];
	int count = 0;

	void Add(const Collider& c)
	{
		if (count < MAX)
		{
			part[count++] = c;
		}
	}
};

bool Collider_Overlap(const Collider& a, const ColliderSet& b);

#endif