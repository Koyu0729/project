#include "main.h"
#include "manager.h"
#include "game.h"

#include "camera.h"
#include "player.h"

#include "sky.h"

//背景オブジェクト
#include "backgroundObjectManager.h"

//ステージブロック
#include "stageBlockManager.h"
#include "stageOuterFloorAndWalls.h"

//床ブロック
#include "groundBlockManager.h"

//ゴールobj
#include "goalBuilding.h"
#include "previousRunMarker.h"

//UI
#include "speedLineEffect.h"

#include "gameTime.h"

#include "comboCounterUI.h"
#include "bassDebugUI.h"
#include "bonusGauge.h"
#include "distanceCounter.h"

#include "polygon2D.h"

//エフェクト
#include "particleEffectManager.h"
#include "particle.h"

//ロードデータ
#include "gameDataLoader.h"

//シーン
#include "result.h"

//リザルトデータ
#include "GameData.h"

//オプションUI
#include "optionUI.h"

void Game::SetLoadData(const GameLoadData& loadData)
{
	m_LoadData = loadData;
	m_HasLoadData = true;
}

void Game::LoadDataIfNeeded()
{
	if (m_HasLoadData)
	{
		return;
	}

	if (!GameDataLoader::LoadStageData("asset\\data\\stageData.json", m_LoadData))
	{
		printf("stageData.json の読み込みに失敗したため、デフォルトデータを使用します。\n");

		m_LoadData = GameDataLoader::CreateDefaultGameLoadData();
	}

	m_HasLoadData = true;
}

void Game::BuildScene()
{
	Camera* camera = AddGameObject<Camera>(SceneLayer::Camera);

	if (camera != nullptr)
	{
		camera->SetYawPitch(0.0, -0.30f);
	}

	// 通常ステージの背景に夜空を描く。
	AddGameObject<CitySky>(SceneLayer::DepthSorted);

	Player* player = AddGameObject<Player>(SceneLayer::Foreground);

	if (player != nullptr)
	{
		player->SetMainState(PlayerMainState::Wait);
		player->SetVisible(false);
	}

	StageBlockManager* stageBlockManager = AddGameObject<StageBlockManager>(SceneLayer::SceneObjects);

	GoalBuilding* goalBuilding = AddGameObject<GoalBuilding>(SceneLayer::SceneObjects);

	(void)goalBuilding;

	// コースの高さに合わせて街を置く
	BackgroundObjectManager* backgroundObjectManager =
		AddGameObject<BackgroundObjectManager>(SceneLayer::SceneObjects);

	if (camera != nullptr && stageBlockManager != nullptr &&
		backgroundObjectManager != nullptr)
	{
		const float groundSurfaceY =
			m_LoadData.ground.center.y + m_LoadData.ground.halfSize.y;
		backgroundObjectManager
			->SetLayout(*camera, *stageBlockManager, groundSurfaceY);
	}

	GroundBlockManager* groundBlockManager = AddGameObject<GroundBlockManager>(SceneLayer::SceneObjects);

	if (groundBlockManager != nullptr)
	{
		groundBlockManager->SetGroundData(
			m_LoadData.ground
		);

		groundBlockManager->CreateFloorTiles(
			this,
			stageBlockManager,
			true
		);
	}

	if (stageBlockManager != nullptr)
	{
		// コースの外側に街の床と壁を置く
		StageOuterFloorAndWalls* outerFloorAndWalls =
			AddGameObject<StageOuterFloorAndWalls>(
				SceneLayer::StageOuterFloorAndWalls
			);
		outerFloorAndWalls->SetLayout(
			m_LoadData.ground,
			*stageBlockManager,
			StageOuterFloorAndWalls::Lighting::NightCity
		);

		// 前回走った距離に目印を置く
		const float previousDistance = GameData::ResultDistance;
		if (player && previousDistance > 0.0f)
		{
			const float startZ = player->GetPosition().z;
			float leftX, rightX;
			if (stageBlockManager->GetWalkableXRange(
					startZ + previousDistance,
					0.0f,
					leftX,
					rightX
				))
			{
				// 目印の高さをコースの床に合わせる
				const GroundLoadData& ground = m_LoadData.ground;
				const float floorTopY = ground.center.y + ground.halfSize.y +
					2.0f * ground.tileHalfSizeY + 0.01f;
				auto* marker =
					AddGameObject<PreviousRunMarker>(SceneLayer::Particles);
				marker->SetLayout(
					*player,
					previousDistance,
					startZ,
					leftX,
					rightX,
					floorTopY
				);
			}
		}
	}

	ParticleEffectManager* particleEffectManager = AddGameObject<ParticleEffectManager>(SceneLayer::Particles);

	Particle* fireWorkParticle = AddGameObject<Particle>(SceneLayer::Particles);

	Particle* floatParticle = AddGameObject<Particle>(SceneLayer::Particles);

	Particle* rainParticle = AddGameObject<Particle>(SceneLayer::Particles);

	Particle* playerSparkParticle = AddGameObject<Particle>(SceneLayer::Particles);

	Particle* playerLandingParticle = AddGameObject<Particle>(SceneLayer::Particles);

	if (particleEffectManager != nullptr)
	{
		particleEffectManager->SetParticle(
			ParticleEffectType::FireWork,
			fireWorkParticle
		);

		particleEffectManager->SetParticle(
			ParticleEffectType::Float,
			floatParticle
		);

		particleEffectManager->SetParticle(
			ParticleEffectType::Rain,
			rainParticle
		);

		particleEffectManager->SetParticle(
			ParticleEffectType::PlayerSpark,
			playerSparkParticle
		);

		particleEffectManager->SetParticle(
			ParticleEffectType::PlayerLanding,
			playerLandingParticle
		);
	}

	// 走る速さに合わせてスピード線を出す
	AddGameObject<SpeedLineEffect>(SceneLayer::Hud);
	BonusGaugeUI* gauge = AddGameObject<BonusGaugeUI>(SceneLayer::Hud);

	if (gauge != nullptr)
	{
		gauge->SetSize(
			32.0f,
			180.0f
		);
	}

	// 走行中のコンボ数、距離、残り時間を表示する。
	AddGameObject<ComboCounterUI>(SceneLayer::Hud);
	AddGameObject<DistanceCounter>(SceneLayer::Hud);
	Time* time = AddGameObject<Time>(SceneLayer::Hud);

	Polygon2D* readme = AddGameObject<Polygon2D>(SceneLayer::Hud);

	if (readme != nullptr)
	{
		readme->SetTexture("asset\\texture\\readme.png");

		float width = 238.5f;
		float height = 543.0f;
		float marginX = 20.0f;
		float marginY = 20.0f;

		readme->SetRect(
			(float)SCREEN_WIDTH - width - marginX,
			(float)SCREEN_HEIGHT - height - marginY,
			width,
			height
		);
	}

	// デバッグ用にBGMの低音の強さを表示する
	AddGameObject<BassDebugUI>(SceneLayer::Hud);

	AddGameObject<OptionUI>(SceneLayer::Overlay);

	// シーンの生成が終わってから、更新中に使う参照を渡す。
	if (camera != nullptr)
	{
		camera->SetSceneReferences(player, stageBlockManager);
	}

	if (player != nullptr)
	{
		player->SetSceneReferences(camera, stageBlockManager, time);
	}

	m_BgmPlayer = AudioManager::CreatePlayer();

	SePlayParams bgm;
	bgm.cueName = "randBGM";
	bgm.categoryId = BGM;
	bgm.volume = 0.3f;
	bgm.loopCount = CRIATOMPLAYER_FORCE_LOOP;

	m_BgmPlaybackId = AudioManager::PlaySeStart(m_BgmPlayer, bgm);
}

void Game::Init()
{
	m_GoalCameraFinishWaitFrame = 0;
	m_HasChangedToResult = false;

	LoadDataIfNeeded();

	BuildScene();
}

void Game::Uninit()
{
	if (m_BgmPlaybackId != -1)
	{
		AudioManager::StopPlayback(m_BgmPlaybackId, true);
		m_BgmPlaybackId = -1;
	}

	if (m_BgmPlayer != nullptr)
	{
		AudioManager::DestroyPlayer(m_BgmPlayer);
		m_BgmPlayer = nullptr;
	}

	Scene::Uninit();

	kickUI = nullptr;

	m_HasLoadData = false;

	m_GoalCameraFinishWaitFrame = 0;
	m_HasChangedToResult = false;
}

void Game::Update()
{
	Scene::Update();

#ifdef _DEBUG
	if (GetAsyncKeyState('F') & 0x0001)
	{
		Scene* scene = Manager::GetScene();

		if (scene != nullptr)
		{
			ParticleEffectManager* particleEffectManager = scene->GetGameObject<ParticleEffectManager>();

			if (particleEffectManager != nullptr)
			{
				Vector3 fireworkCenter = Vector3(25.0f, 18.0f, 13.0f);

				const int fireworkCount = 8;
				const int particlesPerFirework = 300;

				const float radius = 8.0f;
				const float height = 5.0f;

				for (int i = 0; i < fireworkCount; i++)
				{
					float angle = XM_2PI * (float)i / (float)fireworkCount;

					Vector3 fireworkPosition = fireworkCenter;

					fireworkPosition.x += cosf(angle) * radius;
					fireworkPosition.z += sinf(angle) * radius;
					fireworkPosition.y += height;

					particleEffectManager->EmitFireWork(
						fireworkPosition,
						particlesPerFirework
					);
				}
			}
		}
	}
#endif

	if (m_BgmPlayer != nullptr)
	{
		AudioManager::ApplyVolumeToPlayer(
			m_BgmPlayer,
			BGM,
			0.3f
		);
	}

	if (m_HasChangedToResult)
	{
		return;
	}

	Player* player = GetGameObject<Player>();

	Time* time = GetGameObject<Time>();

	Camera* camera = GetGameObject<Camera>();

	if (time != nullptr && time->IsTimeUp())
	{
		m_HasChangedToResult = true;

		if (player != nullptr)
		{
			GameData::ResultDistance = player->GetProgressDistance();
		}
		else
		{
			GameData::ResultDistance = 0.0f;
		}

		Manager::SetScene<Result>();
		return;
	}

	if (player != nullptr && player->IsDead())
	{
		m_HasChangedToResult = true;

		GameData::ResultDistance = player->GetProgressDistance();

		Manager::SetScene<Result>();
		return;
	}

	if (camera == nullptr)
	{
		return;
	}

	if (!camera->IsGoalCameraFinished())
	{
		return;
	}

	m_GoalCameraFinishWaitFrame++;

	if (m_GoalCameraFinishWaitFrame < 600)
	{
		return;
	}

	m_HasChangedToResult = true;

	if (player != nullptr)
	{
		GameData::ResultDistance = player->GetProgressDistance();
	}
	else
	{
		GameData::ResultDistance = 0.0f;
	}

	Manager::SetScene<Result>();
}

void Game::Draw()
{
	Scene::Draw();
}