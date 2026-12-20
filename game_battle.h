/*============================================================================
Contents   :  [game_battle.h]

Author     : Chin Qing You
LastUpdate : 2026/11/23
-----------------------------------------------------------------------------

============================================================================*/
#ifndef GAME_BATTLE_H
#define GAME_BATTLE_H

#include "health.h"
#include "BattleRules.h"		

const int INVENTORY_SIZE = 5;

void Battle_Initialize();
void Battle_Finalize();

void Battle_Update(float delta_time);

bool Battle_Serve(const int slots[], int count, int opening);								

bool Battle_IsWon();		// boss HP 0
bool Battle_IsLost();		// player HP 0

bool Battle_AddDish(const FoodData& food, CookQuality quality);

CookQuality Battle_GetSlotQuality(int slot);
void Battle_SetMessage(const char* message);

ServeResult Battle_PreviewServe(const int slots[], int count);

const Order&	Battle_GetOrder();
int				Battle_GetOrderNumber();		
float			Battle_GetOrderTimeLeft();		
const Health&	Battle_GetBossHealth();
const Health&	Battle_GetPlayerHealth();
bool			Battle_IsSlotUsed(int slot);
const FoodData& Battle_GetSlot(int slot);		
const char*		Battle_GetMessage();		
void			Battle_DamagePlayer(float damage);

bool			   Battle_IsServing();									// dishes are in the air
ServeResult		   Battle_PreviewServe(const int slots[], int count);	// what this serve would do now (nothing changes)
const ServeResult& Battle_GetLastServe();								// the serve that landed last

void  Battle_SetOpening(int kind);
int   Battle_GetOpening();
bool  Battle_IsOpening();
const FoodData* Battle_GetSpitBack();

#endif 