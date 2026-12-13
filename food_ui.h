/*============================================================================
Contents   :  [food_ui.h]

Author     : Chin Qing You
LastUpdate : 2026/11/21
-----------------------------------------------------------------------------

============================================================================*/
#ifndef FOOD_UI_H
#define FOOD_UI_H

void FoodUI_SetVisible(bool visible);

void FoodUI_Draw();								
void FoodUI_DrawInput(float x, float y, float width);

void FoodUI_Open();		
void FoodUI_Close();	
bool FoodUI_IsOpen();

int FoodUI_TakeSentId();

#endif 
