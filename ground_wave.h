/*============================================================================
Contents   :  [ground_wave.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/21
-----------------------------------------------------------------------------

============================================================================*/
#ifndef GROUND_WAVE_H
#define GROUND_WAVE_H

void GroundWave_Initialize();
void GroundWave_Finalize();
void GroundWave_Update(float delta_time);

void  GroundWave_Start(float x, float z);
bool  GroundWave_IsActive();
float GroundWave_HeightAt(float x, float z);

#ifdef _DEBUG
void  GroundWave_DebugDraw();		
#endif

#endif
