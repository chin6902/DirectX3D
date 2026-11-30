/*============================================================================
Contents   :  [camera_free.cpp]

Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <cmath>

#include "camera_free.h"
#include "input_keyboard.h"

#ifdef _DEBUG
#include "imgui.h"
#endif

using namespace DirectX;

static constexpr float MOVE_SPEED_PER_SECOND = 5.0f;
static constexpr float ROTATION_SPEED_PER_SECOND = XM_PI;
static constexpr float ZOOM_SPEED_PER_SECOND = 30.0f;

void FreeCamera::CopyFrom(const Camera& other)
{
	m_Fov = other.GetFov();
	LookTo(other.GetPosition(), other.GetFront(), { 0.0f, 1.0f, 0.0f });
}

void FreeCamera::Update(float delta_time)
{
	XMVECTOR position = XMLoadFloat3(&m_Position);
	XMVECTOR front = XMLoadFloat3(&m_Front);
	const XMVECTOR right = XMLoadFloat3(&m_Right);
	const XMVECTOR world_up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

	const float move = MOVE_SPEED_PER_SECOND * delta_time;
	const float turn = ROTATION_SPEED_PER_SECOND * delta_time;

	// --- move: W/S on the ground plane ---
	const XMVECTOR flat_front = XMVector3Normalize(XMVectorSetY(front, 0.0f));

	if (InputKeyboard_IsPress(KK_W)) { position += flat_front * move; }
	if (InputKeyboard_IsPress(KK_S)) { position -= flat_front * move; }
	if (InputKeyboard_IsPress(KK_D)) { position += right * move; }
	if (InputKeyboard_IsPress(KK_A)) { position -= right * move; }
	if (InputKeyboard_IsPress(KK_Q)) { position += world_up * move; }
	if (InputKeyboard_IsPress(KK_E)) { position -= world_up * move; }

	// --- look around ---
	if (InputKeyboard_IsPress(KK_RIGHT)) { front = XMVector3TransformNormal(front, XMMatrixRotationY(turn)); }
	if (InputKeyboard_IsPress(KK_LEFT)) { front = XMVector3TransformNormal(front, XMMatrixRotationY(-turn)); }
	if (InputKeyboard_IsPress(KK_UP)) { front = XMVector3TransformNormal(front, XMMatrixRotationAxis(right, -turn)); }
	if (InputKeyboard_IsPress(KK_DOWN)) { front = XMVector3TransformNormal(front, XMMatrixRotationAxis(right, turn)); }

	if (fabsf(XMVectorGetY(XMVector3Normalize(front))) > 0.99f)
	{
		front = XMLoadFloat3(&m_Front);
	}

	// --- zoom ---
	if (InputKeyboard_IsPress(KK_T)) { m_Fov -= ZOOM_SPEED_PER_SECOND * delta_time; }
	if (InputKeyboard_IsPress(KK_Y)) { m_Fov += ZOOM_SPEED_PER_SECOND * delta_time; }
	m_Fov = std::clamp(m_Fov, 1.0f, 120.0f);

	XMFLOAT3 new_position, new_front;
	XMStoreFloat3(&new_position, position);
	XMStoreFloat3(&new_front, front);

	LookTo(new_position, new_front, { 0.0f, 1.0f, 0.0f });  
}

void FreeCamera::DrawDebugUI()
{
#ifdef _DEBUG
	ImGui::Begin("Free camera");

	ImGui::Text("Position  %.2f, %.2f, %.2f", m_Position.x, m_Position.y, m_Position.z);
	ImGui::Text("Front     %.2f, %.2f, %.2f", m_Front.x, m_Front.y, m_Front.z);
	ImGui::DragFloat("FOV", &m_Fov, 0.5f, 1.0f, 120.0f);

	ImGui::End();
#endif
}

static FreeCamera g_FreeCamera;

FreeCamera& FreeCamera_Get()
{
	return g_FreeCamera;
}
