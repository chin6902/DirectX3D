/*============================================================================
Contents   :  [player_mode.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/08
-----------------------------------------------------------------------------

============================================================================*/
#ifndef PLAYER_MODE_H
#define PLAYER_MODE_H

enum InputMode
{
    kInput_Explore,
    kInput_Focus,
    kInput_Cooking,
    kInput_Inspect,
    kInput_Max,
};

void PlayerMode_Initialize();
void PlayerMode_Finalize();

void PlayerMode_Update(float real_delta_time);

InputMode PlayerMode_Get();
float PlayerMode_GetFocusGauge();
bool  PlayerMode_CanFocus();
bool  PlayerMode_IsMouseLook();

#endif
