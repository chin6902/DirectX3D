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
