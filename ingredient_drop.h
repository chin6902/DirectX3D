/*============================================================================
Contents   :  [ingredient_drop.h]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#ifndef INGREDIENT_DROP_H
#define INGREDIENT_DROP_H

struct Ingredient;		

void IngredientDrop_Initialize();
void IngredientDrop_Finalize();
void IngredientDrop_Update(float delta_time);

void IngredientDrop_Toss(const Ingredient& item);	

void IngredientDrop_DrawDecals();		
void IngredientDrop_DrawBillboards();	
void IngredientDrop_DrawLabels();		

int  IngredientDrop_GetCount();

#endif
