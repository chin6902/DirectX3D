/*============================================================================
Contents   :  [plate_rack.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/12
-----------------------------------------------------------------------------

============================================================================*/
#ifndef PLATE_RACK_H
#define PLATE_RACK_H

void PlateRack_Initialize();
void PlateRack_Finalize();

void PlateRack_Update();		
void PlateRack_Draw();			
void PlateRack_DrawNames();		

bool PlateRack_IsSelected(int slot);
int  PlateRack_GetSelected(int slots[]);	
bool PlateRack_Serve();						

#endif
