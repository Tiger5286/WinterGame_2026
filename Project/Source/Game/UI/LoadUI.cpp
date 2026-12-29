#include "LoadUI.h"
#include "DxLib.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "Game.h"
#include "Resource/ResourceManager.h"
#include "Resource/Font.h"

namespace
{
	// 文字
	constexpr const wchar_t* kFontKey = L"MainFont30";
	constexpr const wchar_t* kLoadText = L"NOW LOADING";
	constexpr unsigned int kTextColor = 0xffffff;
	constexpr int kTextY = 520;
	constexpr int kTextLeft = 362;
	constexpr int kTextRight = 932;
	constexpr int kBlinkCycleFrame = 120;	// 1回の点滅にかかるフレーム数
	constexpr int kMinAlpha = 100;
	constexpr int kMaxAlpha = 255;

	// ゲージのマス
	constexpr int kCellNum = 24;
	constexpr float kCellWidth = 19.0f;
	constexpr float kCellHeight = 22.0f;
	constexpr float kCellInterval = 24.0f;	// マスの左端から次のマスの左端まで
	constexpr float kCellSlant = 10.0f;		// 上の辺を右にずらす幅
	constexpr float kGaugeLeft = 359.0f;
	constexpr float kGaugeTop = 574.0f;
	constexpr unsigned int kCellColor = 0x1ad9ff;
	constexpr unsigned int kHeadCellColor = 0xd9ffff;	// 埋まっている途中のマス
	constexpr int kEmptyCellAlpha = 45;

	// マスの光
	constexpr int kGlowNum = 3;				// 重ねる枚数
	constexpr float kGlowInterval = 2.0f;	// 1枚ごとに広げる幅
	constexpr int kGlowAlpha = 22;
	constexpr int kHighlightAlpha = 70;		// マスの上側のつや
	constexpr float kHighlightRate = 0.4f;	// つやの高さ(マスに対する割合)

	// ゲージの枠
	constexpr float kFrameLeft = 343.0f;
	constexpr float kFrameTop = 565.0f;
	constexpr float kFrameWidth = 584.0f;
	constexpr float kFrameHeight = 40.0f;
	constexpr float kFrameSlant = 18.0f;
	constexpr float kFrameThickness = 1.5f;
	constexpr unsigned int kFrameColor = 0x126e8c;
	constexpr unsigned int kFrameBackColor = 0x040913;
	constexpr int kFrameBackAlpha = 190;

	// ゲージの伸び方
	constexpr float kLerpT = 0.12f;
	constexpr float kSnapDiff = 0.005f;	// 差がこれより小さくなったら目標の値にする

	// 上の辺を右にずらした平行四辺形を描画する
	void DrawSlantBox(float left, float top, float width, float height, float slant, unsigned int color, bool isFill, float thickness = 1.0f)
	{
		DrawQuadrangleAA(
			left + slant, top,
			left + width + slant, top,
			left + width, top + height,
			left, top + height,
			color, isFill, thickness);
	}

	// fillRate 0:空 / 1:埋まっている
	void DrawCell(float left, float fillRate)
	{
		// 空のマス
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, kEmptyCellAlpha);
		DrawSlantBox(left, kGaugeTop, kCellWidth, kCellHeight, kCellSlant, kCellColor, true);

		if (fillRate <= 0.0f) return;

		// 周りの光
		SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(kGlowAlpha * fillRate));
		for (int i = kGlowNum; i >= 1; i--)
		{
			const float spread = kGlowInterval * i;
			DrawSlantBox(left - spread, kGaugeTop - spread, kCellWidth + spread * 2, kCellHeight + spread * 2, kCellSlant, kCellColor, true);
		}

		// 本体
		const unsigned int color = fillRate < 1.0f ? kHeadCellColor : kCellColor;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * fillRate));
		DrawSlantBox(left, kGaugeTop, kCellWidth, kCellHeight, kCellSlant, color, true);

		// 上側のつや
		SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(kHighlightAlpha * fillRate));
		DrawSlantBox(left + kCellSlant * (1.0f - kHighlightRate), kGaugeTop,
			kCellWidth, kCellHeight * kHighlightRate, kCellSlant * kHighlightRate, 0xffffff, true);
	}
}

void LoadUI::Update()
{
	m_blinkFrame = (m_blinkFrame + 1) % kBlinkCycleFrame;

	m_showRate = std::lerp(m_showRate, m_loadRate, kLerpT);
	if (std::abs(m_loadRate - m_showRate) < kSnapDiff)
	{
		m_showRate = m_loadRate;
	}
}

void LoadUI::Draw() const
{
	const int font = ResourceManager::GetInstance().GetFont(kFontKey)->GetHandle();

	// 透明度を波で変えて、ゆっくり点滅させる
	const float wave = std::cos(DX_TWO_PI_F * m_blinkFrame / kBlinkCycleFrame);	// -1～1
	const float rate = (wave + 1.0f) / 2.0f;	// 0～1
	const int alpha = kMinAlpha + static_cast<int>((kMaxAlpha - kMinAlpha) * rate);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawStringToHandle(kTextLeft, kTextY, kLoadText, kTextColor, font);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 進み具合(右揃え)
	const std::wstring percent = std::to_wstring(static_cast<int>(m_showRate * 100)) + L"%";
	const int width = GetDrawStringWidthToHandle(percent.c_str(), static_cast<int>(percent.size()), font);
	DrawStringToHandle(kTextRight - width, kTextY, percent.c_str(), kTextColor, font);

	DrawGauge();
}

void LoadUI::DrawGauge() const
{
	// 枠
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kFrameBackAlpha);
	DrawSlantBox(kFrameLeft, kFrameTop, kFrameWidth, kFrameHeight, kFrameSlant, kFrameBackColor, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawSlantBox(kFrameLeft, kFrameTop, kFrameWidth, kFrameHeight, kFrameSlant, kFrameColor, false, kFrameThickness);

	// マス(左から順に埋まる)
	for (int i = 0; i < kCellNum; i++)
	{
		const float fillRate = std::clamp(m_showRate * kCellNum - i, 0.0f, 1.0f);
		DrawCell(kGaugeLeft + kCellInterval * i, fillRate);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
