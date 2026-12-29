#include "SceneResult.h"
#include "DxLib.h"
#include <string>
#include <vector>
#include "Game.h"
#include "System/PadInput.h"
#include "System/FadeManager.h"
#include "SceneMain.h"
#include "SceneStageSelect.h"
#include "SceneManager.h"
#include "Resource/ResourceManager.h"
#include "Resource/Graph.h"
#include "Game/UI/ResultUI.h"

namespace
{
	// 背景
	constexpr const wchar_t* kBackgroundKey = L"ResultBackground";
	constexpr int kBackgroundBlackAlpha = 170;	// 背景に重ねる黒の濃さ

	// メニューの一番上の項目の座標
	constexpr int kMenuX = Game::kScreenWidth / 2;
	constexpr int kMenuY = 510;
}

SceneResult::SceneResult(SceneManager& sceneManager, const ResultData& data) :
	SceneBase(sceneManager),
	m_data(data)
{
}

SceneResult::~SceneResult()
{
	// シーンの切り替え待ちの間に作られて、ロードされないまま消えることもあるので確認する
	if (m_hasBackground)
	{
		ResourceManager::GetInstance().Delete(kBackgroundKey);
	}
}

void SceneResult::Load()
{
	// 遊んだステージのロード画面と同じ画像を背景に使う
	const std::wstring path = SceneMain::MakeLoadBackgroundPath(m_data.stage);
	ResourceManager::GetInstance().LoadGraph(path, kBackgroundKey);
	m_hasBackground = true;
}

void SceneResult::Init()
{
	m_pUI = std::make_unique<ResultUI>(m_data);

	std::vector<Menu::ItemInfo> infos;
	Menu::ItemInfo info = {
		.name = m_data.isClear ? L"もう一度遊ぶ" : L"リトライ",
		.action = [this]() { m_sceneManager.ChangeScene(std::make_shared<SceneMain>(m_sceneManager, m_data.stage), true, true); }
	};
	infos.push_back(info);

	info.name = L"ステージセレクトへ";
	info.action = [this]() { m_sceneManager.ChangeScene(std::make_shared<SceneStageSelect>(m_sceneManager), true); };
	infos.push_back(info);

	m_menu.Init(infos, kMenuX, kMenuY);
}

void SceneResult::Update()
{
	// 戦績を表示し終わるまでは、メニューを操作できない
	if (!m_pUI->IsFinished())
	{
		// Aボタンで表示演出を飛ばす
		if (PadInput::GetInstance().IsTriggerd(XINPUT_BUTTON_A))
		{
			m_pUI->Skip();
		}
		// 画面が見えるようになってから演出を始める
		else if (FadeManager::GetInstance().IsNotFading())
		{
			m_pUI->Update();
		}
		return;
	}

	m_menu.Update();
}

void SceneResult::Draw()
{
	DrawBackground();
	m_pUI->Draw();
	if (m_pUI->IsFinished())
	{
		m_menu.Draw();
	}

#ifdef _DEBUG
	DrawString(0, 0, L"SceneResult", 0xffffff);
#endif
}

void SceneResult::DrawBackground() const
{
	const int handle = ResourceManager::GetInstance().GetGraph(kBackgroundKey)->GetHandle();
	DrawExtendGraph(0, 0, Game::kScreenWidth, Game::kScreenHeight, handle, false);

	// 文字を見やすくするために暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kBackgroundBlackAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
