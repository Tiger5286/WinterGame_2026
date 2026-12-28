#include "StageSelectUI.h"
#include "DxLib.h"
#include <cmath>
#include "Game.h"
#include "Resource/ResourceManager.h"
#include "Resource/Font.h"

namespace
{
	constexpr int kCenterX = Game::kScreenWidth / 2;
	constexpr unsigned int kColor = 0xffffff;

	// ステージ名の枠
	constexpr int kFrameCenterY = 325;
	constexpr int kFrameWidth = 380;
	constexpr int kFrameHeight = 114;
	constexpr int kFrameThickness = 3;
	constexpr int kFrameAlpha = 150;	// 枠の中の黒の濃さ

	constexpr const wchar_t* kNameFontKey = L"StageSelectFont";

	// 矢印
	constexpr int kArrowOffsetX = 250;		// 画面中央からの距離
	constexpr float kArrowSwingWidth = 6.0f;	// 左右に揺れる幅
	constexpr int kArrowSwingCycleFrame = 90;	// 1往復にかかるフレーム数
	constexpr int kArrowAlpha = 255;
	constexpr int kArrowDisableAlpha = 50;	// その方向に進めないときの濃さ

	// 操作案内
	constexpr const wchar_t* kGuideText = L"Aボタンでステージ開始";
	constexpr const wchar_t* kGuideFontKey = L"MainFont30";
	constexpr int kGuideCenterY = 510;

	// 指定した座標が中心になるように文字を描画する
	void DrawCenterText(int centerX, int centerY, const std::wstring& text, const wchar_t* fontKey)
	{
		const int font = ResourceManager::GetInstance().GetFont(fontKey)->GetHandle();
		const int width = GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), font);
		const int height = GetFontSizeToHandle(font);
		DrawStringToHandle(centerX - width / 2, centerY - height / 2, text.c_str(), kColor, font);
	}

	void DrawArrow(int centerX, const std::wstring& text, bool isEnable)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, isEnable ? kArrowAlpha : kArrowDisableAlpha);
		DrawCenterText(centerX, kFrameCenterY, text, kNameFontKey);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

StageSelectUI::StageSelectUI(const std::vector<std::wstring>& stageNames) :
	m_stageNames(stageNames)
{
}

void StageSelectUI::Update()
{
	m_swingFrame = (m_swingFrame + 1) % kArrowSwingCycleFrame;
}

void StageSelectUI::Draw() const
{
	// ステージ名の枠
	const int left = kCenterX - kFrameWidth / 2;
	const int right = kCenterX + kFrameWidth / 2;
	const int top = kFrameCenterY - kFrameHeight / 2;
	const int bottom = kFrameCenterY + kFrameHeight / 2;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kFrameAlpha);
	DrawBox(left, top, right, bottom, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	for (int i = 0; i < kFrameThickness; i++)
	{
		DrawBox(left + i, top + i, right - i, bottom - i, kColor, false);
	}

	DrawCenterText(kCenterX, kFrameCenterY, m_stageNames[m_selectIndex], kNameFontKey);

	// 矢印(進める方向だけ、外側に向かって揺らす)
	const bool canLeft = m_selectIndex > 0;
	const bool canRight = m_selectIndex < static_cast<int>(m_stageNames.size()) - 1;
	const float wave = std::sin(DX_TWO_PI_F * m_swingFrame / kArrowSwingCycleFrame);
	const int swing = static_cast<int>(wave * kArrowSwingWidth);
	DrawArrow(kCenterX - kArrowOffsetX - (canLeft ? swing : 0), L"←", canLeft);
	DrawArrow(kCenterX + kArrowOffsetX + (canRight ? swing : 0), L"→", canRight);

	// 操作案内
	DrawCenterText(kCenterX, kGuideCenterY, kGuideText, kGuideFontKey);
}
