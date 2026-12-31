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
const int TYPE_CHARGE = 3;		
const bool TYPING_ON = false;

void Basket_Initialize();
void Basket_Finalize();
void Basket_Update(float real_delta_time);

bool Basket_Add(const Ingredient& item, Ingredient* pushed);

int  Basket_GetCount();
bool Basket_CanType();					    // enough pickups for one typed ingredient
void Basket_WaitForTyped(int request_id);	// the word was sent: its ingredient comes into the basket

void Basket_Draw();						// slots and pictures
void Basket_DrawText();					// names, keys and hints

#endif
