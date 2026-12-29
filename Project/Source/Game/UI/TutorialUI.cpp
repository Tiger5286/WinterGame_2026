#include "TutorialUI.h"
#include "DxLib.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <unordered_map>
#include "Game.h"
#include "Resource/ResourceManager.h"
#include "Resource/Font.h"

namespace
{
	constexpr int kLayer = 3;

	constexpr const wchar_t* kTextFontKey = L"MainFont30";
	constexpr const wchar_t* kSubTextFontKey = L"TutorialSubFont";

	constexpr unsigned int kTextColor = 0xffffff;
	constexpr unsigned int kSubTextColor = 0xb8c4d0;
	constexpr unsigned int kAccentColor = 0x1ad9ff;
	constexpr unsigned int kClearColor = 0x5cff8a;
	constexpr unsigned int kPanelColor = 0x040913;

	// 枠(ハッキングの盤面と重ならないように、画面の上に置く)
	constexpr int kPanelWidth = 680;
	constexpr int kPanelHeight = 96;
	constexpr int kPanelLeft = (Game::kScreenWidth - kPanelWidth) / 2;
	constexpr int kPanelTop = 75;
	constexpr int kPanelRight = kPanelLeft + kPanelWidth;
	constexpr int kPanelBottom = kPanelTop + kPanelHeight;
	constexpr int kPanelAlpha = 200;
	constexpr int kPanelThickness = 2;
	constexpr int kGaugeHeight = 6;		// 達成度のゲージ(枠の一番下)

	// 枠の中の配置
	constexpr int kButtonCenterX = kPanelLeft + 60;
	constexpr int kTextLeft = kPanelLeft + 120;
	constexpr int kClearRight = kPanelRight - 24;
	constexpr int kCenterY = kPanelTop + (kPanelHeight - kGaugeHeight) / 2;
	constexpr int kTextOffsetY = 17;	// 2行のときに、中心から上下にずらす幅

	constexpr const wchar_t* kClearText = L"OK!";

	// 完了の表示
	constexpr const wchar_t* kCompleteText = L"チュートリアル完了";
	constexpr const wchar_t* kCompleteFontKey = L"TitleFont";
	constexpr int kCompleteCenterY = Game::kScreenHeight / 2;
	constexpr int kCompleteBandHalfHeight = 85;
	constexpr int kCompleteFadeFrame = 20;	// 完全に見えるまでのフレーム数

	// 表示が切り替わったときに、上から下りてくる演出
	constexpr int kAppearFrame = 12;
	constexpr int kAppearOffsetY = 30;

	// ボタンの動かし方
	enum class Motion
	{
		Tilt,	// 倒す
		Push,	// 1回押す
		Hold,	// 長押しする
	};

	// ボタンの形
	enum class Shape
	{
		Circle,		// スティックやAボタン
		Shoulder,	// 肩のボタン(RBなど)
		FaceButtons,	// ABXYの4つのボタン
	};

	// ボタンの絵
	struct ButtonInfo
	{
		const wchar_t* label;
		Motion motion;
		unsigned int color;
		unsigned int labelColor;
		Shape shape = Shape::Circle;
	};
	constexpr unsigned int kStickColor = 0xe8eef4;
	constexpr unsigned int kStickLabelColor = 0x101820;
	constexpr unsigned int kAButtonColor = 0x3fae4a;
	constexpr unsigned int kBButtonColor = 0xd0453f;
	constexpr unsigned int kXButtonColor = 0x3a78d0;
	constexpr unsigned int kYButtonColor = 0xd9a520;
	constexpr unsigned int kAlertColor = 0xff8a3c;
	const std::unordered_map<std::wstring, ButtonInfo> kButtonInfos = {
		{ L"LStick", { L"L", Motion::Tilt, kStickColor, kStickLabelColor } },
		{ L"RStick", { L"R", Motion::Tilt, kStickColor, kStickLabelColor } },
		{ L"LStickPush", { L"L", Motion::Push, kStickColor, kStickLabelColor } },
		{ L"A", { L"A", Motion::Push, kAButtonColor, kTextColor } },
		{ L"AHold", { L"A", Motion::Hold, kAButtonColor, kTextColor } },
		{ L"RB", { L"RB", Motion::Push, kStickColor, kStickLabelColor, Shape::Shoulder } },
		{ L"LTHold", { L"LT", Motion::Hold, kStickColor, kStickLabelColor, Shape::Shoulder } },
		{ L"RTHold", { L"RT", Motion::Hold, kStickColor, kStickLabelColor, Shape::Shoulder } },
		{ L"ABXY", { L"", Motion::Push, kTextColor, kTextColor, Shape::FaceButtons } },
		{ L"Alert", { L"!", Motion::Push, kAlertColor, kTextColor } },
	};
	constexpr float kHoldRate = 0.75f;			// 長押しの動きのうち、押している時間の割合
	constexpr float kStickBaseRadius = 32.0f;
	constexpr float kStickRadius = 21.0f;
	constexpr float kStickTiltWidth = 9.0f;		// 倒す動きの幅
	constexpr float kStickPushScale = 0.78f;	// 押し込んだときの大きさ
	constexpr float kShoulderHalfWidth = 34.0f;		// 肩のボタンの、土台の大きさの半分
	constexpr float kShoulderHalfHeight = 24.0f;
	constexpr float kShoulderEdge = 6.0f;			// 土台とボタンの大きさの差
	constexpr float kShoulderRound = 10.0f;			// 角の丸み
	constexpr float kFaceButtonOffset = 20.0f;		// ABXYの、中心からの距離
	constexpr float kFaceButtonRadius = 11.0f;
	constexpr int kStickCycleFrame = 90;
	constexpr int kCircleDivNum = 48;
	constexpr unsigned int kStickBaseColor = 0x3a4654;

	int GetFontHandle(const wchar_t* key)
	{
		return ResourceManager::GetInstance().GetFont(key)->GetHandle();
	}

	int GetTextWidth(const std::wstring& text, int font)
	{
		return GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), font);
	}

	// 縦の中心を指定して文字を描画する
	void DrawTextCenterY(int left, int centerY, const std::wstring& text, unsigned int color, int font)
	{
		DrawStringToHandle(left, centerY - GetFontSizeToHandle(font) / 2, text.c_str(), color, font);
	}
}

TutorialUI::TutorialUI() :
	UIBase(kLayer)
{
}

TutorialUI::~TutorialUI()
{
}

void TutorialUI::Init()
{
}

void TutorialUI::Update()
{
	m_frame++;
}

void TutorialUI::Draw()
{
	if (m_isComplete)
	{
		DrawComplete();
	}
	else
	{
		DrawStep();
	}
}

void TutorialUI::DrawComplete() const
{
	const float rate = (std::min)(static_cast<float>(m_frame) / kCompleteFadeFrame, 1.0f);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kPanelAlpha * rate));
	DrawBox(0, kCompleteCenterY - kCompleteBandHalfHeight, Game::kScreenWidth, kCompleteCenterY + kCompleteBandHalfHeight, kPanelColor, true);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	const int font = GetFontHandle(kCompleteFontKey);
	const int left = (Game::kScreenWidth - GetTextWidth(kCompleteText, font)) / 2;
	DrawTextCenterY(left, kCompleteCenterY, kCompleteText, kAccentColor, font);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TutorialUI::DrawStep() const
{
	const float appearRate = (std::min)(static_cast<float>(m_frame) / kAppearFrame, 1.0f);
	const int offsetY = static_cast<int>(-kAppearOffsetY * (1.0f - appearRate) * (1.0f - appearRate));
	const bool isClear = m_rate >= 1.0f;
	const unsigned int color = isClear ? kClearColor : kAccentColor;

	// 枠
	const int top = kPanelTop + offsetY;
	const int bottom = kPanelBottom + offsetY;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kPanelAlpha * appearRate));
	DrawBox(kPanelLeft, top, kPanelRight, bottom, kPanelColor, true);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * appearRate));
	// 達成度のゲージ
	const int gaugeRight = kPanelLeft + static_cast<int>(kPanelWidth * std::clamp(m_rate, 0.0f, 1.0f));
	DrawBox(kPanelLeft, bottom - kGaugeHeight, gaugeRight, bottom, color, true);
	for (int i = 0; i < kPanelThickness; i++)
	{
		DrawBox(kPanelLeft + i, top + i, kPanelRight - i, bottom - i, color, false);
	}

	// ボタンと説明文
	const int centerY = kCenterY + offsetY;
	DrawButton(kButtonCenterX, centerY);
	const int font = GetFontHandle(kTextFontKey);
	if (m_subText.empty())
	{
		DrawTextCenterY(kTextLeft, centerY, m_text, kTextColor, font);
	}
	else
	{
		DrawTextCenterY(kTextLeft, centerY - kTextOffsetY, m_text, kTextColor, font);
		DrawTextCenterY(kTextLeft, centerY + kTextOffsetY, m_subText, kSubTextColor, GetFontHandle(kSubTextFontKey));
	}
	if (isClear)
	{
		DrawTextCenterY(kClearRight - GetTextWidth(kClearText, font), centerY, kClearText, kClearColor, font);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TutorialUI::SetStep(const std::wstring& button, const std::wstring& text, const std::wstring& subText)
{
	m_button = button;
	m_text = text;
	m_subText = subText;
	m_rate = 0.0f;
	m_frame = 0;
}

void TutorialUI::SetComplete()
{
	m_isComplete = true;
	m_frame = 0;
}

void TutorialUI::DrawButton(int centerX, int centerY) const
{
	auto it = kButtonInfos.find(m_button);
	if (it == kButtonInfos.end())
	{
		assert(false && "TutorialUI::DrawButton() : ボタンの名前が不正です");
		return;
	}
	const ButtonInfo& info = it->second;

	// 実際の動かし方が伝わるように動かす
	const float wave = std::sin(DX_TWO_PI_F * m_frame / kStickCycleFrame);
	float x = static_cast<float>(centerX);
	float radius = kStickRadius;
	switch (info.motion)
	{
	case Motion::Tilt:
		x += wave * kStickTiltWidth;
		break;
	case Motion::Push:
		radius *= std::lerp(1.0f, kStickPushScale, (std::max)(wave, 0.0f));
		break;
	case Motion::Hold:
		if (m_frame % kStickCycleFrame < kStickCycleFrame * kHoldRate)
		{
			radius *= kStickPushScale;
		}
		break;
	}
	const float y = static_cast<float>(centerY);
	if (info.shape == Shape::FaceButtons)
	{
		// 押す向きが進む向きになるので、実際の配置と同じ形に並べる
		DrawCircleAA(x, y + kFaceButtonOffset, kFaceButtonRadius, kCircleDivNum, kAButtonColor, true);
		DrawCircleAA(x + kFaceButtonOffset, y, kFaceButtonRadius, kCircleDivNum, kBButtonColor, true);
		DrawCircleAA(x - kFaceButtonOffset, y, kFaceButtonRadius, kCircleDivNum, kXButtonColor, true);
		DrawCircleAA(x, y - kFaceButtonOffset, kFaceButtonRadius, kCircleDivNum, kYButtonColor, true);
		return;
	}
	if (info.shape == Shape::Shoulder)
	{
		// 押し込みの割合を、ボタンの大きさにも使う
		const float scale = radius / kStickRadius;
		const float halfWidth = (kShoulderHalfWidth - kShoulderEdge) * scale;
		const float halfHeight = (kShoulderHalfHeight - kShoulderEdge) * scale;
		DrawRoundRectAA(x - kShoulderHalfWidth, y - kShoulderHalfHeight, x + kShoulderHalfWidth, y + kShoulderHalfHeight,
			kShoulderRound, kShoulderRound, kCircleDivNum, kStickBaseColor, true);
		DrawRoundRectAA(x - halfWidth, y - halfHeight, x + halfWidth, y + halfHeight,
			kShoulderRound, kShoulderRound, kCircleDivNum, info.color, true);
	}
	else
	{
		DrawCircleAA(static_cast<float>(centerX), y, kStickBaseRadius, kCircleDivNum, kStickBaseColor, true);
		DrawCircleAA(x, y, radius, kCircleDivNum, info.color, true);
	}

	const int font = GetFontHandle(kSubTextFontKey);
	const int labelLeft = static_cast<int>(x) - GetTextWidth(info.label, font) / 2;
	DrawTextCenterY(labelLeft, centerY, info.label, info.labelColor, font);
}
