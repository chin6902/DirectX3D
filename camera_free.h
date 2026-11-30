/*============================================================================
Contents   :  [camera_free.h]
              
Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------
	WASD        : move (flat)
	Q / E       : up / down
	Arrow keys  : look around
	T / Y       : zoom (FOV)
============================================================================*/
#ifndef CAMERA_FREE_H
#define CAMERA_FREE_H

#include "camera.h"

class FreeCamera : public Camera
{
public:
	void CopyFrom(const Camera& other);

	void Update(float delta_time) override;
	void DrawDebugUI();
};

FreeCamera& FreeCamera_Get();

#endif
