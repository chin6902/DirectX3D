/*============================================================================
Contents   :  [ingredient_icon.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/25
-----------------------------------------------------------------------------

============================================================================*/
#ifndef INGREDIENT_ICON_H
#define INGREDIENT_ICON_H

#include <DirectXMath.h>

const int kIconPlateMain = 33;			// round
const int kIconPlateSeasoning = 34;		// square

void IngredientIcon_Initialize();
void IngredientIcon_Finalize();

// On the screen, in the middle of (cx, cy)
void IngredientIcon_DrawSprite(int icon, float cx, float cy, float size,
	const DirectX::XMFLOAT3& color = { 1.0f, 1.0f, 1.0f }, float alpha = 1.0f);

// In the world, facing the camera
void IngredientIcon_DrawBillboard(int icon, const DirectX::XMFLOAT3& position, float size,
	const DirectX::XMFLOAT4& color = { 1.0f, 1.0f, 1.0f, 1.0f });

// The colour of a rarity: white, blue, gold
DirectX::XMFLOAT3 IngredientIcon_RarityColor(int rarity);

int IngredientIcon_GetTexture();
void IngredientIcon_GetUV(int icon, float* u, float* v, float* w, float* h);

#endif