/*============================================================================
Contents   :  [dish_picture.h]

Author     : Chin Qing You
LastUpdate : 2026/12/27
-----------------------------------------------------------------------------
The picture of a cooked dish. At once: put together from our own pictures.
When the AI's picture is finished, that one is shown instead.
============================================================================*/
#ifndef DISH_PICTURE_H
#define DISH_PICTURE_H

#include <DirectXMath.h>
#include <vector>

struct FoodData;		// FoodData.h
struct Ingredient;		// Ingredient.h

void DishPicture_Initialize();
void DishPicture_Finalize();
void DishPicture_Update();		// every frame: looks if a picture is finished

void DishPicture_Request(const FoodData& dish, const std::vector<Ingredient>& items);
bool DishPicture_IsPainting(const FoodData& dish);		// the AI is still busy with it

void DishPicture_DrawSprite(const FoodData& dish, float cx, float cy, float size);
void DishPicture_DrawCanvas(const FoodData& dish, float cx, float cy, float size);		// on a card
void DishPicture_DrawBillboard(const FoodData& dish, const DirectX::XMFLOAT3& position, float size);

#endif
