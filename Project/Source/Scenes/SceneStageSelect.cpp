#include "SceneStageSelect.h"
#include "DxLib.h"
#include "System/PadInput.h"
#include "SceneManager.h"
#include "SceneMain.h"
#include "SceneTutorial.h"
#include "SceneTitle.h"
#include "Resource/ResourceManager.h"
#include "Game/GameObjectManager.h"
#include "Game/GameObjects/Camera/Camera.h"
#include "Game/GameObjects/StageSelect/StageSelectBackground.h"
#include "Game/UI/StageSelectUI.h"
#include "Utility/Vector3.h"
#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace
{
	struct StageInfo
	{
		std::wstring name;		// 画面に表示する名前
		std::wstring modelKey;	// 背景モデルの登録名
		std::wstring modelPath;	// 背景モデルのファイルパス
		Vector3 cameraPos;		// 背景を見回すカメラの位置
		std::function<std::shared_ptr<SceneBase>(SceneManager&)> createScene;	// 選んだときに始まるシーンを作る関数
	};

	// ステージの一覧(ステージを増やすときはここに追加する)
	const std::vector<StageInfo> kStages = {
		{
			L"チュートリアル",
			L"StageSelectModelTutorial",
			L"data/stages/tutorial/models/TutorialStage.mv1",
			{ 3000.0f, 600.0f, 2400.0f },
			[](SceneManager& sm) { return std::make_shared<SceneTutorial>(sm); }
		},
		{
			L"ステージ1",
			L"StageSelectModel1",
			L"data/stages/stage1/models/Stage1VisualDetail.mv1",
			{ 0.0f, 400.0f, 900.0f },
			[](SceneManager& sm) { return std::make_shared<SceneMain>(sm, 1); }
		},
		{
			// 見た目用のモデルがまだないので、仮で当たり判定用のモデルを使う
			L"ステージ2",
			L"StageSelectModel2",
			L"data/stages/stage2/models/Stage2StaticCol.mv1",
			{ 3600.0f, 700.0f, -5200.0f },
			[](SceneManager& sm) { return std::make_shared<SceneMain>(sm, 2); }
		}
	};
}

SceneStageSelect::SceneStageSelect(SceneManager& sceneManager) :
	SceneBase(sceneManager)
{
}

SceneStageSelect::~SceneStageSelect()
{
	for (const auto& stage : kStages)
	{
		ResourceManager::GetInstance().Delete(stage.modelKey);
	}
}

void SceneStageSelect::Load()
{
	for (const auto& stage : kStages)
	{
		ResourceManager::GetInstance().LoadModel(stage.modelPath, stage.modelKey);
	}
}

void SceneStageSelect::Init()
{
	std::vector<std::wstring> modelKeys;
	std::vector<std::wstring> names;
	for (const auto& stage : kStages)
	{
		modelKeys.push_back(stage.modelKey);
		names.push_back(stage.name);
	}

	m_pGameObjectManager = std::make_unique<GameObjectManager>();

	m_pBackground = std::make_shared<StageSelectBackground>(modelKeys);
	m_pGameObjectManager->Add(m_pBackground);

	m_pCamera = std::make_shared<Camera>();
	m_pGameObjectManager->Add(m_pCamera);
	// 最初のステートはプレイヤーが必要なので、Updateの前に見回しに切り替える
	m_pCamera->StartLookAround(kStages[m_cameraIndex].cameraPos);

	m_pUI = std::make_unique<StageSelectUI>(names);
}

void SceneStageSelect::Update()
{
	UpdateInput();

	m_pGameObjectManager->Update();
	UpdateCameraStage();
	m_pUI->Update();
}

void SceneStageSelect::Draw()
{
	m_pGameObjectManager->Draw();
	m_pUI->Draw();

#ifdef _DEBUG
	DrawString(0, 0, L"SceneStageSelect", 0xffffff);
	DrawString(0, 16, L"AボタンでSceneMain BボタンでSceneTitle", 0xffffff);
#endif
}

void SceneStageSelect::UpdateInput()
{
	auto& input = PadInput::GetInstance();

	if (input.IsTriggerd(XINPUT_BUTTON_DPAD_RIGHT, true))
	{
		m_selectIndex++;
	}
	if (input.IsTriggerd(XINPUT_BUTTON_DPAD_LEFT, true))
	{
		m_selectIndex--;
	}
	m_selectIndex = std::clamp(m_selectIndex, 0, static_cast<int>(kStages.size()) - 1);
	m_pUI->SetSelectIndex(m_selectIndex);
	m_pBackground->SetNextIndex(m_selectIndex);

	if (input.IsTriggerd(XINPUT_BUTTON_A))
	{
		m_sceneManager.ChangeScene(kStages[m_selectIndex].createScene(m_sceneManager), true, true);
	}
	else if (input.IsTriggerd(XINPUT_BUTTON_B))
	{
		m_sceneManager.ChangeScene(std::make_shared<SceneTitle>(m_sceneManager), true);
	}
}

void SceneStageSelect::UpdateCameraStage()
{
	const int showIndex = m_pBackground->GetShowIndex();
	if (m_cameraIndex == showIndex) return;

	// 背景が入れ替わるのは真っ暗な瞬間なので、カメラの移動は見えない
	m_cameraIndex = showIndex;
	m_pCamera->StartLookAround(kStages[m_cameraIndex].cameraPos);
}
