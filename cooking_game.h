/*============================================================================
Contents   :  [cooking_game.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/10
-----------------------------------------------------------------------------

============================================================================*/
#ifndef COOKING_GAME_H
#define COOKING_GAME_H

#include <memory>

struct FoodData;

struct CookingInput
{
	float x = 0.0f, y = 0.0f;
	float vx = 0.0f, vy = 0.0f;
	bool down = false;
	bool pressed = false;
	bool released = false;
};

class CookingGame
{
public:
	virtual ~CookingGame() = default;

	virtual void Update(float delta_time, const CookingInput& input) = 0;
	virtual void Draw() const = 0;

	virtual bool IsDone() const = 0;
	virtual float GetScore() const = 0;
	virtual const char* GetName() const = 0;
	virtual const char* GetHint() const = 0;
};

//factory
std::unique_ptr<CookingGame> CookingGame_CreatePrep();
std::unique_ptr<CookingGame> CookingGame_CreateFor(const FoodData& food);

#endif#pragma once
