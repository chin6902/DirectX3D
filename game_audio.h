/*============================================================================
Contents   :  [game_audio.h]

Author     : Chin Qing You
LastUpdate : 2026/08/27
-----------------------------------------------------------------------------

============================================================================*/
#ifndef GAME_AUDIO_H
#define GAME_AUDIO_H

enum SoundId
{
	SND_NONE = -1,

	// --- music ---
	SND_BGM_TITLE,
	SND_BGM_BATTLE,
	SND_GAME_CLEAR,
	SND_GAME_OVER,

	// --- menus ---
	SND_BUTTON_SELECT,
	SND_BUTTON_CHOOSE,

	// --- basket ---
	SND_PICKUP,
	SND_PICK,
	SND_THROW_AWAY,
	SND_REFUSE,

	// --- cooking ---
	SND_COOK_START,
	SND_SIZZLE,
	SND_BUBBLE,
	SND_FLIP,
	SND_CATCH,
	SND_DROP,
	SND_SHAKE,
	SND_SPLASH,
	SND_SALT,
	SND_DISH_PERFECT,
	SND_DISH_GOOD,
	SND_DISH_BAD,

	// --- player and order ---
	SND_JUMP,
	SND_HURT,
	SND_REVEAL,
	SND_TIME_LOW,
	SND_TIME_UP,

	// --- serve ---
	SND_SERVE,
	SND_SERVE_MET,
	SND_SERVE_MISS,
	SND_OPENING,

	// --- boss ---
	SND_POT_LAND,
	SND_ROLL,
	SND_BOSS_JUMP,
	SND_BOSS_SLAM,
	SND_SPIT,

	SOUND_ID_COUNT,
};

void GameAudio_Initialize();
void GameAudio_Finalize();

void GameAudio_Play(SoundId id);
void GameAudio_PlayPitched(SoundId id, float pitch_mul);

void GameAudio_Stop(SoundId id);

enum MusicTrack
{
	MUSIC_NONE = -1,
	MUSIC_TITLE,
	MUSIC_BATTLE,
	MUSIC_TRACK_COUNT,
};

void       GameAudio_PlayMusic(MusicTrack track);
void       GameAudio_StopMusic();
void       GameAudio_UpdateMusic(float delta_time);

#endif
