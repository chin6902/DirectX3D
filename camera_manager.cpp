/*============================================================================
Contents   :  [camera_manager.cpp]

Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------

============================================================================*/
#include "camera_manager.h"
#include "camera.h"
#include "shader_constant.h"
#include "billboard.h"
#include "config.h"

using namespace DirectX;

static Camera* g_pActive{ nullptr };

void CameraManager_SetActive(Camera* camera)
{
	g_pActive = camera;
}

Camera* CameraManager_GetActive()
{
	return g_pActive;
}

void CameraManager_Apply()
{
	if (!g_pActive) { return; }

	ShaderConstant_Get3D().SetViewMatrix(g_pActive->GetViewMatrix());
	ShaderConstant_Get3D().SetProjectionMatrix(g_pActive->GetProjectionMatrix());
	ShaderConstant_Get3D().SetCameraFront(g_pActive->GetFront());

	// billboards always face the camera you are looking through
	Billboard_SetViewMatrix(g_pActive->GetViewMatrix());
}

bool CameraManager_WorldToScreen(const XMFLOAT3& position, float* x, float* y)
{
	if (!g_pActive) { return false; }

	const XMVECTOR world = XMVectorSet(position.x, position.y, position.z, 1.0f);
	const XMVECTOR clip = XMVector4Transform(world, g_pActive->GetViewMatrix() * g_pActive->GetProjectionMatrix());
	const float w = XMVectorGetW(clip);
	if (w <= 0.0f) { return false; }

	*x = (XMVectorGetX(clip) / w * 0.5f + 0.5f) * SCREEN_WIDTH;
	*y = (0.5f - XMVectorGetY(clip) / w * 0.5f) * SCREEN_HEIGHT;
	return true;
}