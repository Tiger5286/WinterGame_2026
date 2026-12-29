#include "SceneMain.h"
#include "DxLib.h"
#include <string>
#include "Game.h"
#include "Game/GameObjectManager.h"
#include "Game/GameObjects/Camera/Camera.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include "Game/GameObjects/Character/Enemies/TestEnemy.h"
#include "Game/GameObjects/Stage/StaticStage.h"
#include "Game/GameObjects/HackPoint.h"
#include "Game/GameObjects/Stage/Barrier.h"
#include "Game/CollisionManager.h"
#include "Resource/ResourceManager.h"
#include "System/ServiceLocator.h"
#include "Components/Component.h"
#include "Components/Transform.h"
#include "Game/HackingManager.h"
#include "System/UIManager.h"
#include "SceneResult.h"
#include "SceneManager.h"
#include "System/PadInput.h"
#include "Game/EnemyPlacer.h"
#include "Game/GameObjects/BoxTrigger.h"
#include "Game/StageGenerator.h"
#include "Game/GameObjects/BattleArea.h"
#include "System/EventManager.h"
#include "ScenePause.h"
#include "Game/SpawnContext.h"
#include "Utility/MyLib.h"
#include "System/EffectManager.h"
#include "System/KeyboardInput.h"
#include "System/Time.h"
#include "Game/GameObjects/SpecialNodeItem.h"

namespace
{
	constexpr const wchar_t* kClearEventName = L"DefeatedBoss";
	constexpr const wchar_t* kEnemyDefeatedEventName = L"EnemyDefeated";

	constexpr const wchar_t* kStageFolderPath = L"data/stages/stage";
	constexpr const wchar_t* kResourcesFilePath = L"/datas/resources.csv";
	constexpr const wchar_t* kGeneralFilePath = L"/datas/general.csv";
	constexpr const wchar_t* kLoadBackgroundFilePath = L"/loadBackground.jpg";
}

SceneMain::SceneMain(SceneManager& sceneManager,int stage):
	SceneBase(sceneManager),
	m_nowStage(stage),
	m_stageFolderPath(kStageFolderPath + std::to_wstring(stage))
{
}

SceneMain::SceneMain(SceneManager& sceneManager, const std::wstring& stageFolderPath) :
	SceneBase(sceneManager),
	m_nowStage(0),
	m_stageFolderPath(stageFolderPath)
{
}

SceneMain::~SceneMain()
{
	// CollisionManagerが消えるのでServiceLocatorの登録を解除
	ServiceLocator::GetInstance().ProvideCollisionManager(nullptr);
	// SceneMainでしか使わないリソースを削除
	ResourceManager::GetInstance().DeleteFromCSV(m_stageFolderPath + kResourcesFilePath);
	clsDx();

	// エフェクトをすべて停止
	EffectManager::GetInstance().StopEffectAll();
}

void SceneMain::Load()
{
	// 必要なリソースをロード
	auto& resourceManager = ResourceManager::GetInstance();
	resourceManager.LoadFromCSV(m_stageFolderPath + kResourcesFilePath);

	m_generalData = MyLib::LoadCSV(m_stageFolderPath + kGeneralFilePath);
}

std::wstring SceneMain::GetLoadBackgroundPath() const
{
	return m_stageFolderPath + kLoadBackgroundFilePath;
}

std::wstring SceneMain::MakeLoadBackgroundPath(int stage)
{
	return kStageFolderPath + std::to_wstring(stage) + kLoadBackgroundFilePath;
}

void SceneMain::Init()
{
	UIManager::GetInstance().Init();

	// CollisionManagerを生成し、ServiceLocatorに登録
	m_pCollisionManager = std::make_unique<CollisionManager>();
	ServiceLocator::GetInstance().ProvideCollisionManager(m_pCollisionManager.get());

	// クリア時の処理をEventManagerに登録
	EventManager::GetInstance().Register(kClearEventName, [this]() { OnClear(); }, shared_from_this());
	// 敵を倒した数を数える
	EventManager::GetInstance().Register(kEnemyDefeatedEventName, [this]() { m_defeatNum++; }, shared_from_this());

	// GameObjectManagerを生成
	m_pGameObjectManager = std::make_shared<GameObjectManager>();
	// ステージを生成
	m_pGameObjectManager->Add(std::make_shared<StaticStage>());

	// プレイヤーを生成
	m_pPlayer = std::make_shared<Player>(); //生成
	m_pPlayer->SetGameObjectManager(m_pGameObjectManager);	// Initの前にgoManagerを渡す
	m_pHackingManager = std::make_shared<HackingManager>();	// hackingManagerを生成
	m_pHackingManager->Init(m_pPlayer);	// プレイヤーを渡して初期化
	m_pPlayer->SetHackingManager(m_pHackingManager);	// プレイヤーにもHackingManagerをセット
	m_pGameObjectManager->Add(m_pPlayer);	// ここでプレイヤーのInitを呼ぶ
	// カメラを生成(プレイヤーの移動後に追従させるため、プレイヤーより後に追加する)
	m_pCamera = std::make_shared<Camera>();
	m_pGameObjectManager->Add(m_pCamera);
	// カメラとプレイヤーにお互いの弱参照を渡す
	m_pPlayer->SetCamera(m_pCamera);
	m_pCamera->SetPlayer(m_pPlayer);

	// ステージ共通のデータを初期化
	InitGeneral();

	// ステージ生成に必要な情報を準備
	SpawnContext::Info stageGenInfo = {
		.pPlayer = m_pPlayer,
		.pGameObjectManager = m_pGameObjectManager,
		.canDropSpecialNode = CanDropSpecialNode()
	};
	// ステージ生成
	StageGenerator::Generate(stageGenInfo, m_stageFolderPath);
}

void SceneMain::Update()
{
	// まだGameObjectManagerが生成されていないなら処理しない
	if (!m_pGameObjectManager) return;

	m_playFrame++;

	UIManager::GetInstance().Update();
	EffectManager::GetInstance().Update();

	m_pCollisionManager->Update();
	m_pGameObjectManager->Update();
	m_pHackingManager->Update();

	// プレイヤーが死んだらゲームオーバー
	if (m_pPlayer->IsDead())
	{
		OnPlayerDead();
		return;
	}

	// startボタンでポーズ
	if (PadInput::GetInstance().IsTriggerd(XINPUT_BUTTON_START))
	{
		m_sceneManager.PushScene(std::make_shared<ScenePause>(m_sceneManager));
		return;
	}

#ifdef _DEBUG
	// Qキーでクリア
	if (CheckHitKey(KEY_INPUT_Q))
	{
		OnClear();
		return;
	}
	// Wキーでボス部屋にテレポート
	if (CheckHitKey(KEY_INPUT_W))
	{
		m_pPlayer->GetComponent<Transform>()->pos = Vector3(5700, 100, 200);
	}
	// Eキーでタイムスケール切り替え
	if (KeyboardInput::GetInstance().IsTriggerd(KEY_INPUT_E))
	{
		auto& time = Time::GetInstance();
		float timeScale = time.GetTimeScale();
		if (timeScale == 1.0f)
		{
			time.SetTimeScale(0.3f);
		}
		else if (timeScale < 1.0f)
		{
			time.SetTimeScale(1.0f);
		}
	}
	// Rキーで特殊ノードを置く
	if (KeyboardInput::GetInstance().IsTriggerd(KEY_INPUT_R))
	{
		m_pGameObjectManager->Add(std::make_shared<SpecialNodeItem>(Vector3(0,100,0), SpecialNodes::Type::Trigger, m_pPlayer));
	}
#endif
}

void SceneMain::Draw()
{
	// まだGameObjectManagerが作られていないなら描画しない
	if (!m_pGameObjectManager) return;

	m_pGameObjectManager->Draw();

	EffectManager::GetInstance().Draw();

	UIManager::GetInstance().Draw();

	m_pHackingManager->Draw();

	DrawCircle(Game::kScreenWidth / 2, Game::kScreenHeight / 2, 10, 0xffffff, false, 3);

#ifdef _DEBUG
	DrawGrid();

	DrawString(0, 0, L"SceneMain", 0xffffff);
	DrawString(0, 16, L"Qキーでクリアする", 0xffffff);
	DrawFormatString(0, 16 * 2, 0xffffff, L"TimeScale : %.1f", Time::GetInstance().GetTimeScale());
#endif
}

void SceneMain::OnClear()
{
	GoToResult(true);
}

void SceneMain::OnPlayerDead()
{
	GoToResult(false);
}

void SceneMain::GoToResult(bool isClear)
{
	const ResultData data = {
		.isClear = isClear,
		.stage = m_nowStage,
		.playFrame = m_playFrame,
		.defeatNum = m_defeatNum,
		.damagedNum = m_pPlayer->GetDamagedNum()
	};
	m_sceneManager.ChangeScene(std::make_shared<SceneResult>(m_sceneManager, data), true);
}

void SceneMain::InitGeneral()
{
	for (const auto& row : m_generalData)
	{
		if (row[0] == L"PlayerPos")
		{
			Vector3 pos = MyLib::ReadVector3(row, 1);
			m_pPlayer->GetComponent<Transform>()->pos = pos;
			m_pPlayer->SetDefaultPos(pos);
		}
		else if (row[0] == L"PlayerRot")
		{
			float rot = std::stof(row[1]);
			rot = MyLib::DegreeToRadian(rot);
			m_pPlayer->SetAngle(rot);
			// プレイヤーを背中側から見るためにカメラの向きは180度回す
			m_pCamera->GetComponent<Transform>()->rot.y = DX_PI_F + rot;
		}
		else if (row[0] == L"BossAppearCameraPos")
		{
			Vector3 pos = MyLib::ReadVector3(row, 1);
			m_pCamera->SetBossAppearPos(pos);
		}
		else if (row[0] == L"BossAppearCameraTargetPos")
		{
			Vector3 target = MyLib::ReadVector3(row, 1);
			m_pCamera->SetBossAppearTarget(target);
		}
		else if (row[0] == L"BossDefeatedCameraPos")
		{
			Vector3 pos = MyLib::ReadVector3(row, 1);
			m_pCamera->SetBossDefeatPos(pos);
		}
		else if (row[0] == L"BossDefeatedCameraRot")
		{
			float rotY = std::stof(row[1]);
			rotY = MyLib::DegreeToRadian(rotY);
			m_pCamera->SetBossDefeatRotY(rotY);
		}
		else
		{
			assert(false && "SceneMain::InitGeneral() : general.csvの書き方が正しくありません");
		}
	}
}
