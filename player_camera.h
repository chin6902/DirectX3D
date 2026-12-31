/*============================================================================
Contents   :  [player_camera.h]

Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------

============================================================================*/
#ifndef PLAYER_CAMERA_H
#define PLAYER_CAMERA_H

#include "camera.h"

class PlayerCamera : public Camera
{
public:
	void Initialize(const DirectX::XMFLOAT3& target, float length, float angle_x, float angle_y);
	void Update(float delta_time) override;

	void SetTargetPosition(const DirectX::XMFLOAT3& target) { m_Target = target; }
	void Orbit(float rotation_angle) { m_AngleY += rotation_angle; }

	DirectX::XMFLOAT3 GetGroundFront() const;
	DirectX::XMFLOAT3 GetGroundRight() const;

	void TurnTowards(const DirectX::XMFLOAT3& point, float turn_speed, float delta_time);
	void Tilt(float rotation_angle);
	void HoldTilt(bool on, float angle, float turn_speed, float delta_time);	// on: go to this tilt. off: back to the player's

	void SetScreenShift(float pixels) { m_ScreenShift = pixels; }
	void SetZoom(float zoom) { m_Zoom = zoom; }

private:
	DirectX::XMFLOAT3 m_Target{};
	float m_Length{ 9.0f };			// distance from the target
	float m_AngleX{ 0.0f };			// looking down
	float m_AngleY{ 0.0f };			// orbit around the target
	float m_ScreenShift{ 0.0f };    // pixels, see SetScreenShift
	float m_Zoom{ 1.0f };
	bool  m_TiltHeld{ false };
	bool  m_TiltReturns{ false };
	float m_TiltBefore{ 0.0f };		// the player's own tilt
};

PlayerCamera& PlayerCamera_Get();

#endif

