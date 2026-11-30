/*============================================================================
Contents   :  [camera.cpp]

Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------

============================================================================*/
#include "camera.h"
#include "config.h"

using namespace DirectX;

void Camera::LookTo(const XMFLOAT3& position, const XMFLOAT3& front, const XMFLOAT3& up)
{
	// rebuild the three directions so they are always at right angles to each other
	const XMVECTOR f = XMVector3Normalize(XMLoadFloat3(&front));
	const XMVECTOR u0 = XMLoadFloat3(&up);
	const XMVECTOR r = XMVector3Normalize(XMVector3Cross(u0, f));   
	const XMVECTOR u = XMVector3Cross(f, r);                        

	m_Position = position;
	XMStoreFloat3(&m_Front, f);
	XMStoreFloat3(&m_Right, r);
	XMStoreFloat3(&m_Up, u);

	XMStoreFloat4x4(&m_View, XMMatrixLookToLH(XMLoadFloat3(&m_Position), f, u));
	UpdateProjection();   
}

void Camera::LookAt(const XMFLOAT3& position, const XMFLOAT3& target)
{
	XMFLOAT3 front;
	XMStoreFloat3(&front, XMLoadFloat3(&target) - XMLoadFloat3(&position));

	LookTo(position, front, { 0.0f, 1.0f, 0.0f });
}

void Camera::UpdateProjection()
{
	const float aspect = static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT);

	XMStoreFloat4x4(&m_Projection, XMMatrixPerspectiveFovLH(XMConvertToRadians(m_Fov), aspect, m_Near, m_Far));
}
