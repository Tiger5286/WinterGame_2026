#include "SceneTitle.h"
#include "DxLib.h"
#include "System/PadInput.h"
#include "SceneManager.h"
#include "SceneStageSelect.h"
#include "Resource/ResourceManager.h"
#include "Resource/Font.h"
#include "Resource/Model.h"

namespace
{
	struct Models
	{
		const wchar_t* path;
		const wchar_t* key;
	};

	const Models pathKey[] = {
		{ L"data/models/player/player.mv1", L"Player" },
		{ L"data/models/player/miniDrone.mv1", L"Drone" },
		{ L"data/stages/stage1/models/stage1VisualDetail.mv1", L"Stage" }
	};

	const VECTOR kCameraPos = { -600,250,1700 };
	const VECTOR kCameraTarget = { -600,250,2200 };
}

SceneTitle::SceneTitle(SceneManager& sceneManager) :
	SceneBase(sceneManager)
{
}

SceneTitle::~SceneTitle()
{
	auto& rm = ResourceManager::GetInstance();
	for (const auto& i : pathKey)
	{
		rm.Delete(i.key);
	}
}

void SceneTitle::Load()
{
	auto& rm = ResourceManager::GetInstance();
	for (const auto& i : pathKey)
	{
		rm.LoadModel(i.path, i.key);
	}
}

void SceneTitle::Init()
{
	auto& rm = ResourceManager::GetInstance();
	m_pPlayerModel = rm.DuplicateModel(L"Player");
	m_pDroneModel = rm.DuplicateModel(L"Drone");
	m_pStageModel = rm.DuplicateModel(L"Stage");

	SetCameraPositionAndTarget_UpVecY(kCameraPos, kCameraTarget);
}

void SceneTitle::Update()
{
	if (PadInput::GetInstance().IsTriggerd(XINPUT_BUTTON_A))
	{
		m_sceneManager.ChangeScene(std::make_shared<SceneStageSelect>(m_sceneManager), true);
		return;
	}
}

void SceneTitle::Draw()
{
	m_pStageModel->Draw();

	// テスト用四角
	//DrawBox(100, 100, 200, 200, 0xffffff, true);

	// テスト用文字
	//Font* font = ResourceManager::GetInstance().GetFont(L"MainFont30");
	//DrawStringToHandle(100, 300, L"フォントテスト用文字列", 0xffffff, font->GetHandle());
//#ifdef _DEBUG
	DrawString(0, 0, L"SceneTitle", 0xffffff);
	DrawString(0, 16, L"AボタンでSceneMainへ", 0xffffff);
	//#endif
}
