/*============================================================================
Contents   :  [player_camera.cpp]

Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include "player_camera.h"
#include "config.h"

using namespace DirectX;

static constexpr float TARGET_HEIGHT = 0.5f;

void PlayerCamera::Initialize(const XMFLOAT3& target, float length, float angle_x, float angle_y)
{
	m_Target = target;
	m_Length = length;
	m_AngleX = angle_x;
	m_AngleY = angle_y;

	Update(0.0f);
}

void PlayerCamera::Update(float /*delta_time*/)
{
	XMFLOAT3 target = m_Target;
	target.y = TARGET_HEIGHT;

	const float length = m_Length * m_Zoom;
	const float half_height = length * tanf(XMConvertToRadians(GetFov()) * 0.5f);
	const float side = m_ScreenShift / (SCREEN_HEIGHT * 0.5f) * half_height;
	const XMFLOAT3 right = GetGroundRight();
	target.x += right.x * side;
	target.z += right.z * side;

	// start behind the target, tilt down (X), then orbit (Y)
	const XMMATRIX rotation = XMMatrixRotationX(m_AngleX) * XMMatrixRotationY(m_AngleY);
	const XMVECTOR offset = XMVector3TransformNormal(XMVectorSet(0.0f, 0.0f, -length, 0.0f), rotation);

	XMFLOAT3 position;
	XMStoreFloat3(&position, XMLoadFloat3(&target) + offset);

	LookAt(position, target);
}

XMFLOAT3 PlayerCamera::GetGroundFront() const
{
	XMFLOAT3 front;
	XMStoreFloat3(&front, XMVector3TransformNormal(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), XMMatrixRotationY(m_AngleY)));
	return front;
}

XMFLOAT3 PlayerCamera::GetGroundRight() const
{
	XMFLOAT3 right;
	XMStoreFloat3(&right, XMVector3TransformNormal(XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), XMMatrixRotationY(m_AngleY)));
	return right;
}

void PlayerCamera::TurnTowards(const XMFLOAT3& point, float turn_speed, float delta_time)
{
	const float dx = point.x - m_Target.x;
	const float dz = point.z - m_Target.z;
	if (dx * dx + dz * dz < 0.0001f)
	{
		return;
	}

	const float target_angle = atan2f(dx, dz);

	float diff = target_angle - m_AngleY;
	diff = atan2f(sinf(diff), cosf(diff));

	const float step = turn_speed * delta_time;
	if (fabsf(diff) <= step)
	{
		m_AngleY = target_angle;
	}
	else
	{
		m_AngleY += (diff > 0.0f) ? step : -step;
	}
}

void PlayerCamera::Tilt(float rotation_angle)
{
	static const float MIN_TILT = XMConvertToRadians(5.0f);
	static const float MAX_TILT = XMConvertToRadians(60.0f);
	m_AngleX = std::clamp(m_AngleX + rotation_angle, MIN_TILT, MAX_TILT);
	if (rotation_angle != 0.0f)
	{
		m_TiltReturns = false;		// the player looks around again: don't pull against the hand
	}
}

void PlayerCamera::HoldTilt(bool on, float angle, float turn_speed, float delta_time)
{
	if (on && !m_TiltHeld && !m_TiltReturns)
	{
		m_TiltBefore = m_AngleX;
	}
	if (!on && m_TiltHeld)
	{
		m_TiltReturns = true;
	}
	m_TiltHeld = on;
	if (!on && !m_TiltReturns)
	{
		return;
	}

	const float goal = on ? angle : m_TiltBefore;
	const float step = turn_speed * delta_time;
	m_AngleX += std::clamp(goal - m_AngleX, -step, step);
	if (!on && m_AngleX == goal)
	{
		m_TiltReturns = false;
	}
}

static PlayerCamera g_PlayerCamera;

PlayerCamera& PlayerCamera_Get()
{
	return g_PlayerCamera;
}
