#include "SceneTitle.h"
#include "DxLib.h"
#include "System/PadInput.h"
#include "SceneManager.h"
#include "SceneStageSelect.h"
#include "Resource/ResourceManager.h"
#include "Game/GameObjectManager.h"
#include "Game/GameObjects/Title/TitleStage.h"
#include "Game/GameObjects/Title/TitlePlayer.h"
#include "Game/GameObjects/Title/TitleDrone.h"
#include "Game/UI/TitleUI.h"
#include "Utility/Vector3.h"
#include "Utility/MyLib.h"

namespace
{
	// ステージモデル(タイトルでしか使わないので、このシーンでロードと解放をする)
	constexpr const wchar_t* kStageModelPath = L"data/stages/stage1/models/Stage1VisualDetail.mv1";
	constexpr const wchar_t* kStageModelKey = L"TitleStageModel";

	// カメラ(プレイヤーが画面の右寄りに映るように、少し左から正面の壁を見る)
	const Vector3 kCameraPos = { -675.0f, 155.0f, 2000.0f };
	const Vector3 kCameraTarget = { -675.0f, 155.0f, 2298.0f };
	constexpr float kCameraFov = 40.0f;	// 度数法
	constexpr float kCameraNear = 20.0f;
	constexpr float kCameraFar = 5000.0f;

	// ライトの向き(壁が白飛びしないように、カメラ側の高い位置から照らす)
	const Vector3 kLightDir = { 0.5f, -1.0f, 0.7f };
}

SceneTitle::SceneTitle(SceneManager& sceneManager) :
	SceneBase(sceneManager)
{
}

SceneTitle::~SceneTitle()
{
	ResourceManager::GetInstance().Delete(kStageModelKey);
}

void SceneTitle::Load()
{
	// プレイヤーとドローンは常にロードされているので、ステージだけロードする
	ResourceManager::GetInstance().LoadModel(kStageModelPath, kStageModelKey);
}

void SceneTitle::Init()
{
	m_pGameObjectManager = std::make_unique<GameObjectManager>();
	m_pGameObjectManager->Add(std::make_shared<TitleStage>(kStageModelKey));
	m_pGameObjectManager->Add(std::make_shared<TitlePlayer>());
	m_pGameObjectManager->Add(std::make_shared<TitleDrone>());

	m_pTitleUI = std::make_unique<TitleUI>();

	InitCamera();
}

void SceneTitle::Update()
{
	m_pGameObjectManager->Update();
	m_pTitleUI->Update();

	if (PadInput::GetInstance().IsTriggerd(XINPUT_BUTTON_A))
	{
		m_sceneManager.ChangeScene(std::make_shared<SceneStageSelect>(m_sceneManager), true);
		return;
	}
}

void SceneTitle::Draw()
{
	m_pGameObjectManager->Draw();
	m_pTitleUI->Draw();

#ifdef _DEBUG
	DrawString(0, 0, L"SceneTitle", 0xffffff);
	DrawString(0, 16, L"AボタンでSceneStageSelectへ", 0xffffff);
#endif
}

void SceneTitle::InitCamera()
{
	// 本編のカメラの設定が残っていることがあるので、すべて設定し直す
	SetupCamera_Perspective(MyLib::DegreeToRadian(kCameraFov));
	SetCameraNearFar(kCameraNear, kCameraFar);
	SetCameraPositionAndTarget_UpVecY(kCameraPos, kCameraTarget);

	SetLightDirection(kLightDir);
}
