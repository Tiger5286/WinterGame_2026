#include "SceneOption.h"
#include "Utility/Vector2Int.h"
#include "Game.h"
#include "DxLib.h"
#include "System/PadInput.h"
#include "System/Settings.h"
#include "SceneManager.h"
#include <algorithm>
#include <vector>

namespace
{
	const Vector2Int kWindowWH = { 760,600 };
	const Vector2Int kWindowLT = { (Game::kScreenWidth - kWindowWH.x) / 2,(Game::kScreenHeight - kWindowWH.y) / 2 };
	constexpr int kWindowEdgeThickness = 5;

	constexpr int kMenuWidth = 620;
	constexpr int kMenuY = 145;	// 一番上の項目のY座標

	// 感度の段階をバーの割合に変換する
	float LevelToBarRate(int level)
	{
		return static_cast<float>(level - Settings::kMinSensitivityLevel) /
			(Settings::kMaxSensitivityLevel - Settings::kMinSensitivityLevel);
	}
}

SceneOption::SceneOption(SceneManager& sceneManager) :
	SceneBase(sceneManager)
{
}

SceneOption::~SceneOption()
{
}

void SceneOption::Init()
{
	auto& data = Settings::GetInstance().GetData();

	std::vector<Menu::ItemInfo> infos;
	infos.push_back(MakeSwitchItem(L"エイムアシスト", data.isAimAssist));
	infos.push_back(MakeSwitchItem(L"カメラ左右反転", data.isInvertCameraX));
	infos.push_back(MakeSwitchItem(L"カメラ上下反転", data.isInvertCameraY));
	infos.push_back(MakeSensitivityItem(L"感度(通常時)", data.sensitivityLevel, m_sensitivityBarRate));
	infos.push_back(MakeSensitivityItem(L"感度(エイム時)", data.aimSensitivityLevel, m_aimSensitivityBarRate));

	// フルスクリーンは切り替えたときに画面モードも変える
	Menu::ItemInfo fullScreen = MakeSwitchItem(L"フルスクリーン", data.isFullScreen);
	fullScreen.action = [this, &data]()
		{
			if (UpdateSwitch(data.isFullScreen))
			{
				ChangeWindowMode(!data.isFullScreen);
			}
		};
	infos.push_back(fullScreen);

	m_menu.Init(infos, Game::kScreenWidth / 2, kMenuY, 1.0f, kMenuWidth);
}

void SceneOption::Update()
{
	auto& input = PadInput::GetInstance();
	// startボタンかBボタンでオプションを終わる
	if (input.IsTriggerd(XINPUT_BUTTON_START) || input.IsTriggerd(XINPUT_BUTTON_B))
	{
		Settings::GetInstance().Save();
		m_sceneManager.PopScene();
		return;
	}

	m_menu.Update();
}

void SceneOption::Draw()
{
	// オプションの枠を描画
	int x1, y1, x2, y2;
	x1 = kWindowLT.x;
	y1 = kWindowLT.y;
	x2 = kWindowLT.x + kWindowWH.x;
	y2 = kWindowLT.y + kWindowWH.y;
	DrawBox(x1, y1, x2, y2, 0x000000, true);
	x1 -= kWindowEdgeThickness - 1;
	y1 -= kWindowEdgeThickness - 1;
	x2 += kWindowEdgeThickness - 1;
	y2 += kWindowEdgeThickness - 1;
	DrawBox(x1, y1, x2, y2, 0xffffff, false, kWindowEdgeThickness);

	m_menu.Draw();

#ifdef _DEBUG
	DrawString(kWindowLT.x, kWindowLT.y, L"SceneOption", 0xffffff);
#endif
}

Menu::ItemInfo SceneOption::MakeSwitchItem(const std::wstring& name, bool& value)
{
	// Switchのactionは選択中に毎フレーム呼ばれる
	return {
		.name = name,
		.action = [this, &value]() { UpdateSwitch(value); },
		.type = Menu::Type::Switch,
		.pSwitch = &value
	};
}

Menu::ItemInfo SceneOption::MakeSensitivityItem(const std::wstring& name, int& level, float& barRate)
{
	barRate = LevelToBarRate(level);

	// Barのactionは選択中に毎フレーム呼ばれる
	auto action = [&level, &barRate]()
		{
			auto& input = PadInput::GetInstance();
			if (input.IsTriggerd(XINPUT_BUTTON_DPAD_RIGHT, true)) level++;
			if (input.IsTriggerd(XINPUT_BUTTON_DPAD_LEFT, true)) level--;
			level = std::clamp(level, Settings::kMinSensitivityLevel, Settings::kMaxSensitivityLevel);
			barRate = LevelToBarRate(level);
		};

	return {
		.name = name,
		.action = action,
		.type = Menu::Type::Bar,
		.pBarRate = &barRate
	};
}

bool SceneOption::UpdateSwitch(bool& value) const
{
	auto& input = PadInput::GetInstance();
	if (input.IsTriggerd(XINPUT_BUTTON_A) ||
		input.IsTriggerd(XINPUT_BUTTON_DPAD_RIGHT, true) ||
		input.IsTriggerd(XINPUT_BUTTON_DPAD_LEFT, true))
	{
		value = !value;
		return true;
	}
	return false;
}
