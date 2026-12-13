/*============================================================================
Contents   :  [kitchen_station.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/13
-----------------------------------------------------------------------------

============================================================================*/
#ifndef KITCHEN_STATION_H
#define KITCHEN_STATION_H

void KitchenStation_Initialize();
void KitchenStation_Finalize();

void KitchenStation_Update(float real_delta_time);	
void KitchenStation_Draw();							

float KitchenStation_GetCameraShift();				
void  KitchenStation_ScreenToWork(int screen_x, int screen_y, float* x, float* y);	

#endif
