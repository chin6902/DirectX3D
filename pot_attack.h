/*============================================================================
Contents   :  [pot_attack.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/23
-----------------------------------------------------------------------------

============================================================================*/
#ifndef POT_ATTACK_H
#define POT_ATTACK_H

enum PotPattern
{
    kPotPattern_HuntScatter,
    kPotPattern_Checker,
    kPotPattern_Roll,
    kPotPattern_Max,
};

void PotAttack_Initialize();
void PotAttack_Finalize();
void PotAttack_Update(float delta_time);
void PotAttack_DrawDecals();	// warnings on the ground
void PotAttack_DrawModels();	// the pots and pans, not in the shadow pass

void PotAttack_Start(int pattern);
void PotAttack_Stop();			// removes everything at once
bool PotAttack_IsActive();
int  PotAttack_GetRollWave();	// rolling waves shown so far: 0, 1 or 2

#endif
