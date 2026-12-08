/*============================================================================
Contents   :  [game_event.h]

Author     : Chin Qing You
LastUpdate : 2026/12/07
-----------------------------------------------------------------------------

============================================================================*/
#include <algorithm>
#include <vector>

#include "game_event.h"

struct Listener
{
	int id;
	GameEvent event;
	GameEventListener call;
};

static std::vector<Listener> g_Listeners;
static std::vector<GameEvent> g_Queue;
static int g_NextId = 1;
static bool g_Dispatching = false;

void GameEvent_Initialize()
{
	g_Listeners.clear();
	g_Queue.clear();
	g_Dispatching = false;
}

void GameEvent_Finalize()
{
	g_Listeners.clear();
	g_Queue.clear();
}

int GameEvent_Subscribe(GameEvent event, GameEventListener listener)
{
	const int id = g_NextId++;
	g_Listeners.push_back({ id, event, listener });
	return id;
}

void GameEvent_Unsubscribe(int id)
{
	for (Listener& l : g_Listeners)
	{
		if (l.id == id)
		{
			l.call = nullptr;
		}
	}
	if (!g_Dispatching)
	{
		std::erase_if(g_Listeners, [](const Listener& l) { return !l.call; });
	}
}

void GameEvent_Post(GameEvent event)
{
	g_Queue.push_back(event);
}

void GameEvent_Dispatch()
{
	std::vector<GameEvent> events;
	events.swap(g_Queue);

	g_Dispatching = true;
	for (GameEvent event : events)
	{
		const size_t count = g_Listeners.size();
		for (size_t i = 0; i < count; ++i)
		{
			if (g_Listeners[i].event != event || !g_Listeners[i].call) { continue; }

			GameEventListener call = g_Listeners[i].call;
			call();
		}
	}

	g_Dispatching = false;

	std::erase_if(g_Listeners, [](const Listener& l) { return !l.call; });
}
