/*============================================================================
Contents   :  [game_event.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/07
-----------------------------------------------------------------------------

============================================================================*/
#ifndef GAME_EVENT_H
#define GAME_EVENT_H

#include <functional>

enum GameEvent
{
    kGameEvent_BossDefeated,
    kGameEvent_PlayerDefeated,
    kGameEvent_ServeLanded,
    kGameEvent_ServeDone,
    kGameEvent_OpeningStarted,
    kGameEvent_Max
};

using GameEventListener = std::function<void()>;

void GameEvent_Initialize();
void GameEvent_Finalize();

int  GameEvent_Subscribe(GameEvent event, GameEventListener listener);	
void GameEvent_Unsubscribe(int id);										

void GameEvent_Post(GameEvent event);	
void GameEvent_Dispatch();

#endif
