#include "TitleUI.h"
#include "DxLib.h"
#include <cmath>
#include <string>
#include "Resource/ResourceManager.h"
#include "Resource/Font.h"

namespace
{
	constexpr int kCenterX = 370;
	constexpr unsigned int kColor = 0xffffff;

	// タイトル
	constexpr const wchar_t* kTitleText = L"HACK BOT";
	constexpr const wchar_t* kTitleFontKey = L"TitleFont";
	constexpr int kTitleY = 262;

	// 入力案内
	constexpr const wchar_t* kGuideText = L"PRESS A BUTTON";
	constexpr const wchar_t* kGuideFontKey = L"MainFont30";
	constexpr int kGuideY = 405;
	constexpr int kBlinkCycleFrame = 120;	// 1回の点滅にかかるフレーム数
	constexpr int kMinAlpha = 60;
	constexpr int kMaxAlpha = 255;

	// kCenterXが中心になるように文字を描画する
	void DrawCenterText(int y, const std::wstring& text, const wchar_t* fontKey)
	{
		const int font = ResourceManager::GetInstance().GetFont(fontKey)->GetHandle();
		const int width = GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), font);
		DrawStringToHandle(kCenterX - width / 2, y, text.c_str(), kColor, font);
	}
}

void TitleUI::Update()
{
	m_blinkFrame = (m_blinkFrame + 1) % kBlinkCycleFrame;
}

void TitleUI::Draw() const
{
	DrawCenterText(kTitleY, kTitleText, kTitleFontKey);

	// 透明度を波で変えて、ゆっくり点滅させる
	const float wave = std::sin(DX_TWO_PI_F * m_blinkFrame / kBlinkCycleFrame);	// -1～1
	const float rate = (wave + 1.0f) / 2.0f;	// 0～1
	const int alpha = kMinAlpha + static_cast<int>((kMaxAlpha - kMinAlpha) * rate);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawCenterText(kGuideY, kGuideText, kGuideFontKey);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
