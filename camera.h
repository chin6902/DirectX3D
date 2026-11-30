/*============================================================================
Contents   :  [camera.h]

Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------
World-space camera. Follows the player; converts world coords to screen.
============================================================================*/
#ifndef CAMERA_H
#define CAMERA_H

#include <DirectXMath.h>

class Camera
{
public:
	virtual ~Camera() = default;

	// each camera moves in its own way
	virtual void Update(float delta_time) = 0;

	DirectX::XMMATRIX GetViewMatrix() const { return DirectX::XMLoadFloat4x4(&m_View); }
	DirectX::XMMATRIX GetProjectionMatrix() const { return DirectX::XMLoadFloat4x4(&m_Projection); }

	const DirectX::XMFLOAT3& GetPosition() const { return m_Position; }
	const DirectX::XMFLOAT3& GetFront() const { return m_Front; }
	const DirectX::XMFLOAT3& GetRight() const { return m_Right; }
	const DirectX::XMFLOAT3& GetUp() const { return m_Up; }

	float GetFov() const { return m_Fov; }
	void  SetFov(float fov_degrees) { m_Fov = fov_degrees; }

protected:
	void LookTo(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT3& front, const DirectX::XMFLOAT3& up);
	void LookAt(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT3& target);   // world up (0,1,0)
	void UpdateProjection();

	DirectX::XMFLOAT3 m_Position{ 0.0f, 0.0f, 0.0f };
	DirectX::XMFLOAT3 m_Front{ 0.0f, 0.0f, 1.0f };
	DirectX::XMFLOAT3 m_Right{ 1.0f, 0.0f, 0.0f };
	DirectX::XMFLOAT3 m_Up{ 0.0f, 1.0f, 0.0f };

	float m_Fov{ 60.0f };     
	float m_Near{ 0.01f };
	float m_Far{ 1000.0f };

private:
	DirectX::XMFLOAT4X4 m_View{};
	DirectX::XMFLOAT4X4 m_Projection{};
};

#endif