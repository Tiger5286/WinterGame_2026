#include "SceneTutorial.h"
#include "SceneManager.h"
#include "SceneStageSelect.h"

namespace
{
	constexpr const wchar_t* kFolderPath = L"data/stages/tutorial";
}

SceneTutorial::SceneTutorial(SceneManager& sceneManager) :
	SceneMain(sceneManager, kFolderPath)
{
}

SceneTutorial::~SceneTutorial()
{
}

void SceneTutorial::OnClear()
{
	m_sceneManager.ChangeScene(std::make_shared<SceneStageSelect>(m_sceneManager), true);
}

void SceneTutorial::OnPlayerDead()
{
	// 使われなかったシーンが消えるときに、今のシーンのリソースまで消してしまうので、
	// 切り替え待ちの間は新しいシーンを作らない
	if (m_sceneManager.IsChanging()) return;

	m_sceneManager.ChangeScene(std::make_shared<SceneTutorial>(m_sceneManager), true);
}
