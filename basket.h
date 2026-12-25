/*============================================================================
Contents   :  [basket.h]

Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#ifndef BASKET_H
#define BASKET_H

struct Ingredient;		

const int BASKET_SIZE = 5;

void Basket_Initialize();
void Basket_Finalize();
void Basket_Update(float real_delta_time);

bool Basket_Add(const Ingredient& item, Ingredient* pushed);

int  Basket_GetCount();
void Basket_Draw();						
void Basket_DrawText();					

#endif
