/*============================================================================
Contents   :  [debug_mode.h]
              
Author     : Chin Qing You
LastUpdate : 2026/11/30
-----------------------------------------------------------------------------

============================================================================*/
#ifndef DEBUG_MODE_H
#define DEBUG_MODE_H

#ifdef _DEBUG
void DebugMode_Update();
bool DebugMode_IsActive();
bool DebugMode_IsFreeCamera();
#else
inline void DebugMode_Update() {}
inline bool DebugMode_IsActive() { return false; }
inline bool DebugMode_IsFreeCamera() { return false; }
#endif

#endif
