/*============================================================================
Contents   :  [cooking.h]

Author     : Chin Qing You
LastUpdate : 2026/12/10
-----------------------------------------------------------------------------

============================================================================*/
#ifndef COOKING_H
#define COOKING_H

void Cooking_Initialize();
void Cooking_Finalize();

void Cooking_Start(int request_id);
void Cooking_Update(float real_delta_time);
void Cooking_Cancel();
bool Cooking_IsActive();			
bool Cooking_IsCooking();			
bool Cooking_IsWaitingForAI();
const char* Cooking_GetDishName();	

void Cooking_DrawUI();

#endif
