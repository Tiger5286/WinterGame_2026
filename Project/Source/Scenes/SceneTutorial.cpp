#include "SceneTutorial.h"
#include "SceneManager.h"
#include "SceneStageSelect.h"
#include "Game/TutorialManager.h"

namespace
{
	constexpr const wchar_t* kFolderPath = L"data/stages/tutorial";
	constexpr const wchar_t* kStepFilePath = L"data/stages/tutorial/datas/tutorialStep.csv";
	constexpr const wchar_t* kPartFilePath = L"data/stages/tutorial/datas/tutorialPart.csv";

	// 完了の表示を出してから、ステージセレクトに戻るまでのフレーム数
	constexpr int kClearedFrame = 150;
}

SceneTutorial::SceneTutorial(SceneManager& sceneManager, int startPart) :
	SceneMain(sceneManager, kFolderPath),
	m_pTutorialManager(std::make_shared<TutorialManager>()),
	m_startPart(startPart)
{
}

SceneTutorial::~SceneTutorial()
{
}

void SceneTutorial::Load()
{
	SceneMain::Load();
	m_pTutorialManager->Load(kStepFilePath, kPartFilePath);
}

void SceneTutorial::Init()
{
	SceneMain::Init();
	m_pTutorialManager->Init(GetPlayer(), GetCamera(), m_startPart);
	m_isInitialized = true;
}

void SceneTutorial::Update()
{
	SceneMain::Update();
	if (m_isInitialized)
	{
		m_pTutorialManager->Update();
	}

	if (m_isCleared && m_clearedFrame < kClearedFrame)
	{
		m_clearedFrame++;
		if (m_clearedFrame == kClearedFrame)
		{
			m_sceneManager.ChangeScene(std::make_shared<SceneStageSelect>(m_sceneManager), true);
		}
	}
}

void SceneTutorial::OnClear()
{
	if (m_isCleared) return;

	m_isCleared = true;
	m_pTutorialManager->Complete();
}

void SceneTutorial::OnPlayerDead()
{
	// 使われなかったシーンが消えるときに、今のシーンのリソースまで消してしまうので、
	// 切り替え待ちの間は新しいシーンを作らない
	if (m_sceneManager.IsChanging()) return;
	// クリアした後はやり直さない
	if (m_isCleared) return;

	m_sceneManager.ChangeScene(std::make_shared<SceneTutorial>(m_sceneManager, m_pTutorialManager->GetPart()), true);
}
