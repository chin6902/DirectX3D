/*============================================================================
Contents   :  [game.cpp]
              
Author     : Chin Qing You
LastUpdate : 2026/06/24
-----------------------------------------------------------------------------

============================================================================*/
#include "game.h"
#include <algorithm>
#include "input_keyboard.h"
#include "input_mouse.h"
#include "texture.h"
#include "sprite.h"
#include "config.h"
#include "debug_ui.h"
#include "sampler.h"
#include "render_state.h"

#include "shader_manager.h"
#include "shader_constant.h"

#include "result.h"
#include "camera.h"
#include "collision.h"
#include "collision_debug.h"
#include "collision3d_debug.h"
#include "scene.h"
#include "fade.h"
#include "game_text.h"
#include "game_audio.h"
#include "mouse_ui.h"
#include "light.h"
#include "grid.h"
#include "mesh_field.h"
#include "camera_free.h"
#include "player_camera.h"
#include "camera_manager.h"
#include "debug_mode.h"
#include "game_object.h"
#include "game_map.h"
#include "cube.h"

#include "billboard.h"
#include "circle_shadow.h"
#include "depth_shadow.h"
#include "render_target.h"

#include "game_player.h"
#include "player_mode.h"
#include "cooking.h"
#include "kitchen_station.h"
#include "food_ui.h"	
#include "battle_ui.h"
#include "game_event.h"
#include "game_battle.h"
#include "game_time.h"
#include "plate_rack.h"
#include "basket.h"
#include "ingredient_drop.h"
#include "ingredient_icon.h"

#include "enemy_manager.h"
#include "game_enemy.h"
#include "game_playerBullet.h"
#include "game_explosion.h"
#include "projectile.h"
#include "serve_popup.h"
#include "ground_wave.h"
#include "pot_attack.h"
#include "dish_picture.h"

using namespace DirectX;

enum State
{
	STATE_PLAYING,
	STATE_PAUSE,
	STATE_LEVELUP,
	STATE_GAMEOVER,
	STATE_GAMECLEAR,
};

static constexpr float END_HOLD_GAMEOVER = 1.40f;
static constexpr float END_HOLD_CLEAR = 2.00f;
static bool g_RunStarted = false;

static constexpr float FOCUS_CAMERA_TURN_SPEED = 4.0f;
static constexpr float INSPECT_ZOOM = 0.85f;
static constexpr float MOUSE_LOOK_SPEED = 0.00125f;
static const float BOSS_TILT = XMConvertToRadians(12.0f);
static constexpr float TILT_SPEED = 1.5f;

static State g_GameState = STATE_PLAYING;
static bool  g_IsChangeScene = false;
static float g_EndTimer = 1.5f;
static float g_RunTime = 0.0f;
static int   g_BgmId = -1;

static constexpr float RIM_STRENGTH = 0.6f;

static void EnterEndState(bool cleared);

static int g_TextureID_Potion{ -1 };
static RenderTarget g_SceneRT;
static constexpr float SCENE_CLEAR_COLOR[4] = { 0.2f, 0.4f, 0.8f, 1.0f };
static constexpr XMFLOAT3 LIGHT_DIRECTION{ -0.5f, -0.9f, 1.0f };        

void Collision_BulletsVsObjects();
void Collision_BulletsVsMapObject();
void Collision_BulletsVsEnemies();
void Collision_PlayerVsEnemies();

void Game_Initialize()
{
	g_GameState = STATE_PLAYING;
	g_IsChangeScene = false;  
	g_EndTimer = 0.0f;
	g_RunTime = 0.0f;
	g_RunStarted = false;

	Texture_Load("Ground", L"assets/textures/bg1.png", true);
	g_TextureID_Potion = Texture_Load(L"assets/textures/potion.png", true);
	RenderTarget_Create(g_SceneRT, "rt/scene", SCREEN_WIDTH, SCREEN_HEIGHT);
	DepthShadow_Initialize();

	ShaderConstant_Get3D().Initialize();
	GameText_Initialize();

	GamePlayer_Initialize({ 0.0f, 0.0f, -12.0f }, 0.0f);

	PlayerCamera_Get().Initialize(GamePlayer_GetPosition(), 9.0f, XMConvertToRadians(25.0f), 0.0f);
	CameraManager_SetActive(&PlayerCamera_Get());
	Cube_Initialize();
	GameMap_Initialize();
	GameObject_Initialize();

	MeshField_Initialize(0.5f, 0.5f, 104, 104, STAGE_RADIUS + 1.0f);	
	//Grid_Initialize();
	GroundWave_Initialize();

	Billboard_Initialize();
	GamePlayerBullet_Initialize();
	GameExplosion_Initialize();
	Projectile_Initialize();
	PotAttack_Initialize();

	GameEvent_Initialize();
	GameEvent_Subscribe(kGameEvent_BossDefeated, []() {EnterEndState(true); });
	GameEvent_Subscribe(kGameEvent_PlayerDefeated, []() {EnterEndState(false); });

	EnemyManager_Initialize();

	EnemyManager_Spawn(kEnemyType_Boss, { 0.0f, 0.0f, 0.0f });

	GameTime_Initialize();
	PlayerMode_Initialize();
	Cooking_Initialize();	
	PlateRack_Initialize();
	KitchenStation_Initialize();
	CircleShadow_Initialize();
	IngredientDrop_Initialize();
	IngredientIcon_Initialize();
	DishPicture_Initialize();
	Basket_Initialize();
	ServePopup_Initialize();

	Light_Initialize();
	// --- UI ---
	MouseUI_Initialize();
	FoodUI_SetVisible(true);
	Battle_Initialize();
	BattleUI_SetVisible(true);

#ifdef _DEBUG
	//Collision_Debug_Initialize();
	Collision3D_Debug_Initialize();
#endif

	Fade_Start(FADE_IN, 1.0f, { 0.0f, 0.0f, 0.0f, 0.0f });
}

void Game_Finalize()
{
#ifdef _DEBUG
	Collision3D_Debug_Finalize();
	//Collision_Debug_Finalize();
#endif
	// ---UI ---
	BattleUI_SetVisible(false);
	Battle_Finalize();
	ServePopup_Finalize();
	FoodUI_SetVisible(false);
	MouseUI_Finalize();

	KitchenStation_Finalize();
	PlateRack_Finalize();
	Cooking_Finalize();
	PlayerMode_Finalize();
	EnemyManager_Finalize();
	GameEvent_Finalize();
	PotAttack_Finalize();
	Projectile_Finalize();
	GameExplosion_Finalize();
	GamePlayerBullet_Finalize();

	Basket_Finalize();
	DishPicture_Finalize();
	IngredientIcon_Finalize();
	IngredientDrop_Finalize();
	CircleShadow_Finalize();
	Light_Finalize();
	Billboard_Finalize();
	GroundWave_Finalize();
	Grid_Finalize();	
	MeshField_Finalize();
	GameMap_Finalize();
	Cube_Finalize();
	CameraManager_SetActive(nullptr);
	GamePlayer_Finalize();

	DepthShadow_Finalize();
	RenderTarget_Release(g_SceneRT);
	Texture_Release("Ground");
	Texture_Release(g_TextureID_Potion);

	GameText_Finalize();

	ShaderConstant_Get3D().Finalize();
}

static void EnterEndState(bool cleared)
{
	if (g_GameState != STATE_PLAYING) { return; }
	g_GameState = cleared ? STATE_GAMECLEAR : STATE_GAMEOVER;
	g_EndTimer = cleared ? END_HOLD_CLEAR : END_HOLD_GAMEOVER;

	GameAudio_StopMusic();
	GameAudio_Stop(SND_SIZZLE);		
	GameAudio_Stop(SND_BUBBLE);
	Result_SetOutcome(cleared, 1, g_RunTime);
}

static void UpdateEndHold(float delta_time)
{
	if (g_EndTimer > 0.0f)
	{
		g_EndTimer -= delta_time;
		return;
	}

	if (!g_IsChangeScene)
	{
		Fade_Start(FADE_OUT, 1.0f, { 0.0f, 0.0f, 0.0f, 1.0f });
		g_IsChangeScene = true;
	}
}

void Game_Update(float delta_time)
{
	if (!DebugUI_WantsInput() && InputKeyboard_IsTrigger(KK_P))
	{
		if (g_GameState == STATE_PLAYING) { g_GameState = STATE_PAUSE; }
		else if (g_GameState == STATE_PAUSE) { g_GameState = STATE_PLAYING; }
	}

	DebugMode_Update();   // F1: debug view, F2: free camera (in debug view)

	switch (g_GameState)
	{
	case STATE_PLAYING:
	{
		g_RunTime += delta_time;

		PlayerMode_Update(delta_time);
		KitchenStation_Update(delta_time);
		ServePopup_Update(delta_time);
		const float world_dt = GameTime_Scale(delta_time);

		GameEvent_Dispatch();
		// --- Bgm ---
		GameAudio_UpdateMusic(delta_time);

		// --- Game Update ---
		GameMap_Update(world_dt);
		GamePlayerBullet_Update(world_dt);
		Projectile_Update(world_dt);
		Battle_Update(world_dt);
		DishPicture_Update();
		Basket_Update(delta_time);
		PlateRack_Update();

		// --- Player Update ---
		if (!DebugMode_IsFreeCamera())
		{
			GamePlayer_Update(world_dt);
		}

		IngredientDrop_Update(world_dt);
		GroundWave_Update(world_dt);

#ifdef _DEBUG
		if (InputKeyboard_IsTrigger(KK_G)) GroundWave_Start(0.0f, 0.0f);
		if (InputKeyboard_IsTrigger(KK_F5)) PotAttack_Start(kPotPattern_HuntScatter);
		if (InputKeyboard_IsTrigger(KK_F6)) PotAttack_Start(kPotPattern_Checker);
		if (InputKeyboard_IsTrigger(KK_F7)) PotAttack_Start(kPotPattern_Roll);

#endif

		// --- Enemy Update ---
		EnemyManager_Update(world_dt);
		PotAttack_Update(world_dt);

		// --- Camera ---
		const bool inspecting = (PlayerMode_Get() == kInput_Inspect);
		const bool exploring = (PlayerMode_Get() == kInput_Explore) || inspecting;

		// Inspect: a little closer, over about 0.15 s
		static float zoom = 1.0f;
		zoom += ((inspecting ? INSPECT_ZOOM : 1.0f) - zoom) * std::min(delta_time * 12.0f, 1.0f);
		PlayerCamera_Get().SetZoom(zoom);

		if (PlayerMode_IsMouseLook() && !DebugMode_IsFreeCamera())
		{
			PlayerCamera_Get().Orbit(InputMouse_GetX() * MOUSE_LOOK_SPEED);
			PlayerCamera_Get().Tilt(InputMouse_GetY() * MOUSE_LOOK_SPEED);
		}
		if (exploring && !DebugMode_IsFreeCamera() && InputKeyboard_IsPress(KK_Q))
		{
			PlayerCamera_Get().Orbit(-XM_PI * delta_time);
		}
		if (exploring && !DebugMode_IsFreeCamera() && InputKeyboard_IsPress(KK_E))
		{
			PlayerCamera_Get().Orbit(XM_PI * delta_time);
		}

		GameEnemy* boss = EnemyManager_FindFirst(kEnemyType_Boss);
		if (!exploring && boss)
		{
			PlayerCamera_Get().HoldTilt(!exploring && boss, BOSS_TILT, TILT_SPEED, delta_time);
		}

		if (exploring && !DebugMode_IsFreeCamera() && InputKeyboard_IsTrigger(KK_H))
		{
			XMVECTOR front = XMLoadFloat3(&GamePlayer_GetFrontVector());
			XMVECTOR spawn = XMLoadFloat3(&GamePlayer_GetAABB().GetCenter());
			spawn += front * 0.8f;

			XMFLOAT3 spawnPos, dir;
			XMStoreFloat3(&spawnPos, spawn);
			XMStoreFloat3(&dir, front);

			GamePlayerBullet_Fire(spawnPos, dir);
		}

		PlayerCamera_Get().SetScreenShift(KitchenStation_GetCameraShift());
		PlayerCamera_Get().SetTargetPosition(GamePlayer_GetPosition());
		PlayerCamera_Get().Update(delta_time);

		// --- collision check ---
		Collision_BulletsVsEnemies();
		Collision_BulletsVsObjects();
		Collision_BulletsVsMapObject();
		Collision_PlayerVsEnemies();

		GamePlayerBullet_CleanUp();
		EnemyManager_CleanUp();
		GameExplosion_Update(world_dt);

		// --- UI ---

		if (!g_RunStarted)
		{
			g_RunStarted = true;
		}
		break;
	}
	case STATE_PAUSE:
		break;

	case STATE_LEVELUP:
		break;

	case STATE_GAMEOVER:
	case STATE_GAMECLEAR:
		GameExplosion_Update(delta_time);
		ServePopup_Update(delta_time);
		UpdateEndHold(delta_time);
		break;
	}

	if (DebugMode_IsFreeCamera())
	{
		FreeCamera_Get().Update(delta_time);
	}

	CameraManager_Apply();   // active camera -> shaders + billboards

	if (g_IsChangeScene && Fade_IsFinished())
	{
		Scene_SetNextScene(SCENE_RESULT);
	}
}

void Game_Draw()
{
#ifdef _DEBUG
	Collision3D_Debug_SetEnabled(false); 
#endif
	DepthShadow_Begin(LIGHT_DIRECTION, GamePlayer_GetPosition());
	GameMap_Draw();
	GameObject_Draw();
	EnemyManager_Draw();
	GamePlayer_Draw();
	DepthShadow_End();
#ifdef _DEBUG
	Collision3D_Debug_SetEnabled(true);
#endif

	// --- render target ---
	RenderTarget_Begin(g_SceneRT, SCENE_CLEAR_COLOR);

	// --- 3D ---
	ShaderConstant_Get3D().Bind();
	ShaderManager_Bind(kShader_3D);
	DepthShadow_Bind();   
	Light_SetDirectionalLight(LIGHT_DIRECTION, { 0.8f, 0.8f, 0.8f, 1.0f }, { 0.4f, 0.4f, 0.4f, 1.0f });

	Sampler_SetFilter(kSamplerFilter_Anisotropic);

	Texture_SetTexture("Ground");
	MeshField_Deform(GroundWave_IsActive() ? GroundWave_HeightAt : nullptr);
	MeshField_Draw();
#ifdef _DEBUG
	GroundWave_DebugDraw();
#endif

	GameMap_Draw();
	GameObject_Draw();

	ShaderConstant_Get3D().SetRimStrength(RIM_STRENGTH);
	EnemyManager_Draw();
	PotAttack_DrawModels();
	GamePlayer_Draw();
	ShaderConstant_Get3D().SetRimStrength(0.0f);

	IngredientDrop_DrawDecals();
	EnemyManager_DrawEffects();
	PotAttack_DrawDecals();

	// --- primitives (world-space lines) ---
	ShaderManager_Bind(kShader_Primitive3D);
	ShaderConstant_Get3D().SetColor({ 0.5f, 1.0f, 0.1f, 1.0f });
	Grid_Draw();

	GamePlayerBullet_Draw();
	GameExplosion_Draw();
	IngredientDrop_DrawBillboards();
	Projectile_Draw();

	ShaderManager_Bind(kShader_Billboard);
	Billboard_Flush();

#ifdef _DEBUG
	ShaderManager_Bind(kShader_Primitive3D);
	ShaderConstant_Get3D().SetColor({ 1.0f, 0.2f, 0.2f, 1.0f });
	Collision3D_Debug_Draw();
#endif

	// --- render target end ---
	RenderTarget_End();
	Sprite_Draw(g_SceneRT.texture_id, 0.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT);

	Basket_Draw();
	PlateRack_Draw();

	// --- text / sprites ---
	Sprite_Flush();
}

#ifdef _DEBUG
#include "imgui.h"

void Game_DrawDebugUI()
{
}
#endif

// ===== rewrite game object with class ======
void Collision_BulletsVsObjects()
{
	for (int i = 0; i < GamePlayerBullet_GetActiveCount(); i++)
	{
		const CollisionAABB bullet = GamePlayerBullet_GetCollision(i);
		if (GamePlayerBullet_IsDestroyed(i)) continue;	

		for (int j = 0; j < OBJECT_MAX; j++)
		{
			const GameObject* object = GameObject_Get(j);
			if (object == nullptr) continue;

			if (bullet.IsOverlap(GameObject_GetAABB(*object)))
			{
				GameExplosion_Spawn(bullet.GetCenter());
				GamePlayerBullet_Destroy(i);
				break;
			}
		}
	}
}

void Collision_BulletsVsMapObject()
{
	for (int i = GamePlayerBullet_GetActiveCount() - 1; i >= 0; i--)
	{
		const CollisionAABB bullet = GamePlayerBullet_GetCollision(i);
		if (GamePlayerBullet_IsDestroyed(i)) continue;

		if (GameMap_CheckCollision(bullet).IsHit())
		{
			GameExplosion_Spawn(bullet.GetCenter());
			GamePlayerBullet_Destroy(i);
		}
	}
}

void Collision_BulletsVsEnemies()
{
	for (int i = GamePlayerBullet_GetActiveCount() - 1; i >= 0; i--)
	{
		const CollisionAABB bullet = GamePlayerBullet_GetCollision(i);
		if (GamePlayerBullet_IsDestroyed(i)) continue;

		for (int j = 0; j < EnemyManager_GetCount(); j++)
		{
			GameEnemy* enemy = EnemyManager_Get(j);
			if (enemy->IsDestroy()) continue;

			if (bullet.IsOverlap(enemy->GetAABB()))
			{
				enemy->TakeDamage(1);
				GameExplosion_Spawn(bullet.GetCenter());
				GamePlayerBullet_Destroy(i);
				break;   // one bullet hits one enemy
			}
		}
	}
}

void Collision_PlayerVsEnemies()
{
	const Collider player = GamePlayer_GetCollider();

	for (int i = 0; i < EnemyManager_GetCount(); i++)
	{
		GameEnemy* enemy = EnemyManager_Get(i);
		if (enemy->IsDestroy()) continue;

		if (Collider_Overlap(player, enemy->GetColliders())) 
		{
			if (GamePlayer_TakeHit(enemy->GetPosition()))
			{
				Battle_DamagePlayer(1.0f);	
			}
			break;   
		}
	}
}

