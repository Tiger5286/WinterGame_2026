#include "SceneLoad.h"
#include "DxLib.h"
#include <algorithm>
#include <string>
#include "Game.h"
#include "SceneManager.h"
#include "System/FadeManager.h"
#include "Resource/ResourceManager.h"
#include "Resource/Graph.h"
#include "Game/GameObjects/Load/LoadDrone.h"
#include "Game/UI/LoadUI.h"
#include "Utility/Vector3.h"
#include "Utility/MyLib.h"

namespace
{
	// ロードがすぐに終わっても、最低でもこのフレーム数は表示する
	constexpr int kMinShowFrame = Game::kFPS;

	// 1フレームの中でロードを進めるのに使う時間(マイクロ秒)
	// 描画の時間を残して60FPSを保つため、1フレーム(約16667)の半分くらいにする
	constexpr LONGLONG kLoadTimePerFrame = 8000;

	// 背景
	constexpr const wchar_t* kBackgroundKey = L"LoadBackground";
	constexpr int kBackgroundBlackAlpha = 170;			// 背景に重ねる黒の濃さ
	constexpr float kBackgroundZoomPerFrame = 0.0002f;	// 1フレームに拡大する割合
	constexpr float kBackgroundMaxScale = 1.1f;

	// カメラ(原点にいるドローンが、ゲージの上に映るようにする)
	const Vector3 kCameraPos = { 0.0f, 10.0f, -190.0f };
	const Vector3 kCameraTarget = { 0.0f, -14.0f, 0.0f };
	constexpr float kCameraFov = 40.0f;	// 度数法
	constexpr float kCameraNear = 20.0f;
	constexpr float kCameraFar = 5000.0f;

	const Vector3 kLightDir = { 0.3f, -0.5f, 1.0f };
}

SceneLoad::SceneLoad(SceneManager& sceneManager, std::shared_ptr<SceneBase> pNextScene) :
	SceneBase(sceneManager),
	m_pNextScene(pNextScene)
{
}

SceneLoad::~SceneLoad()
{
	if (m_hasBackground)
	{
		ResourceManager::GetInstance().Delete(kBackgroundKey);
	}
}

void SceneLoad::Init()
{
	// ロード画面で使うものは、非同期ロードを始める前に用意する
	const std::wstring backgroundPath = m_pNextScene->GetLoadBackgroundPath();
	if (!backgroundPath.empty())
	{
		ResourceManager::GetInstance().LoadGraph(backgroundPath, kBackgroundKey);
		m_hasBackground = true;
	}
	m_pDrone = std::make_shared<LoadDrone>();
	m_pDrone->Init();
	m_pUI = std::make_unique<LoadUI>();
	InitCamera();

	SetUseASyncLoadFlag(true);
	m_pNextScene->Load();
	SetUseASyncLoadFlag(false);
	m_firstLoadNum = GetASyncLoadNum();
}

void SceneLoad::Update()
{
	m_frame++;
	AdvanceLoad();
	m_pDrone->Update();
	m_pUI->SetLoadRate(GetLoadRate());
	m_pUI->Update();

	if (m_isEnd)
	{
		// 次のシーンの初期化はカメラの設定などを変えるので、真っ暗になってからする
		// (この直後に、SceneManagerがロードシーンをポップする)
		if (FadeManager::GetInstance().IsNotFading())
		{
			m_pNextScene->Init();
		}
		return;
	}

	// ロードが終わり、ゲージが埋まって一定時間たったらロードシーンをポップ
	if (GetASyncLoadNum() == 0 && m_pUI->IsFull() && m_frame >= kMinShowFrame)
	{
		m_isEnd = true;
		m_sceneManager.PopScene(true);
	}
}

void SceneLoad::Draw()
{
	DrawBackground();
	m_pDrone->Draw();
	m_pUI->Draw();

#ifdef _DEBUG
	DrawString(0, 0, L"SceneLoad", 0xffffff);
	DrawFormatString(0, 16, 0xffffff, L"%d / %d", m_firstLoadNum - GetASyncLoadNum(), m_firstLoadNum);
#endif
}

void SceneLoad::InitCamera()
{
	// 前のシーンのカメラの設定が残っているので、すべて設定し直す
	SetupCamera_Perspective(MyLib::DegreeToRadian(kCameraFov));
	SetCameraNearFar(kCameraNear, kCameraFar);
	SetCameraPositionAndTarget_UpVecY(kCameraPos, kCameraTarget);

	SetLightDirection(kLightDir);
}

void SceneLoad::AdvanceLoad() const
{
	// 非同期ロードの仕上げはProcessMessageを呼ぶたびに少しずつ進むので、
	// 1フレームに1回だけだと待ち時間が長くなる
	const LONGLONG start = GetNowHiPerformanceCount();
	while (GetASyncLoadNum() > 0 && GetNowHiPerformanceCount() - start < kLoadTimePerFrame)
	{
		// ウィンドウが閉じられたら、終了処理はApplicationに任せる
		if (ProcessMessage() == -1) break;
	}
}

float SceneLoad::GetLoadRate() const
{
	if (m_firstLoadNum == 0) return 1.0f;
	return static_cast<float>(m_firstLoadNum - GetASyncLoadNum()) / m_firstLoadNum;
}

void SceneLoad::DrawBackground() const
{
	// 画像がないシーンでは黒背景のままにする
	if (!m_hasBackground) return;

	// 止まって見えないように、少しずつ拡大する
	const float scale = (std::min)(1.0f + kBackgroundZoomPerFrame * m_frame, kBackgroundMaxScale);
	const int handle = ResourceManager::GetInstance().GetGraph(kBackgroundKey)->GetHandle();
	const int origDrawMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	DrawRotaGraph(Game::kScreenWidth / 2, Game::kScreenHeight / 2, scale, 0.0, handle, false);
	SetDrawMode(origDrawMode);

	// 文字とゲージを見やすくするために暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kBackgroundBlackAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
