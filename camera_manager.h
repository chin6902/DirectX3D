/*============================================================================
Contents   :  [camera_manager.h]
              
Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------

============================================================================*/
#ifndef CAMERA_MANAGER_H
#define CAMERA_MANAGER_H

#include <DirectXMath.h>

class Camera;  

void CameraManager_SetActive(Camera* camera);
Camera* CameraManager_GetActive();

// active camera -> shader view / projection + Billboard_SetViewMatrix
void CameraManager_Apply();

bool CameraManager_WorldToScreen(const DirectX::XMFLOAT3& position, float* x, float* y);

#endif
