#include "ResultUI.h"
#include "DxLib.h"
#include <algorithm>
#include <string>
#include "Game.h"
#include "Resource/ResourceManager.h"
#include "Resource/Font.h"

namespace
{
	constexpr int kCenterX = Game::kScreenWidth / 2;
	constexpr unsigned int kTextColor = 0xffffff;
	constexpr const wchar_t* kTextFontKey = L"MainFont30";

	// 見出し
	constexpr const wchar_t* kClearText = L"STAGE CLEAR";
	constexpr const wchar_t* kGameOverText = L"GAME OVER";
	constexpr const wchar_t* kHeaderFontKey = L"TitleFont";
	constexpr unsigned int kClearColor = 0x1ad9ff;
	constexpr unsigned int kGameOverColor = 0xff4444;
	constexpr int kHeaderCenterY = 115;
	constexpr int kStageNameCenterY = 200;

	// 戦績の枠
	constexpr int kPanelWidth = 520;
	constexpr int kPanelTop = 240;
	constexpr int kPanelBottom = 440;
	constexpr int kPanelAlpha = 170;	// 枠の中の濃さ
	constexpr int kPanelThickness = 2;
	constexpr unsigned int kPanelColor = 0x040913;

	// 戦績の行
	constexpr int kRecordNum = 3;
	constexpr int kRecordCenterY = 280;		// 一番上の行の中心
	constexpr int kRecordInterval = 60;
	constexpr int kRecordPaddingX = 40;		// 枠の端から文字までの幅

	// 表示演出(見出し→戦績を1行ずつの順に出す)
	constexpr int kHeaderFadeFrame = 30;	// 見出しが完全に見えるまでのフレーム数
	constexpr int kCountUpFrame = 30;		// 数字が数え終わるまでのフレーム数
	constexpr int kRecordFadeFrame = 10;	// 行が完全に見えるまでのフレーム数
	constexpr int kRecordDelayFrame = 35;	// 次の行が出始めるまでのフレーム数
	constexpr int kFinishFrame = kHeaderFadeFrame + kRecordDelayFrame * (kRecordNum - 1) + kCountUpFrame;

	// 経過フレームを0～1の割合にする
	float GetRate(int frame, int maxFrame)
	{
		return std::clamp(static_cast<float>(frame) / maxFrame, 0.0f, 1.0f);
	}

	int GetTextWidth(const std::wstring& text, int font)
	{
		return GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), font);
	}

	// 画面の横中央に文字を描画する
	void DrawCenterText(int centerY, const std::wstring& text, unsigned int color, const wchar_t* fontKey)
	{
		const int font = ResourceManager::GetInstance().GetFont(fontKey)->GetHandle();
		const int x = kCenterX - GetTextWidth(text, font) / 2;
		const int y = centerY - GetFontSizeToHandle(font) / 2;
		DrawStringToHandle(x, y, text.c_str(), color, font);
	}

	// フレーム数を「分:秒」の文字にする
	std::wstring MakeTimeText(int frame)
	{
		const int totalSecond = frame / Game::kFPS;
		const int minute = totalSecond / 60;
		const int second = totalSecond % 60;
		// 1桁のときは0をつけて2桁にする
		const std::wstring minuteText = (minute < 10 ? L"0" : L"") + std::to_wstring(minute);
		const std::wstring secondText = (second < 10 ? L"0" : L"") + std::to_wstring(second);
		return minuteText + L":" + secondText;
	}
}

ResultUI::ResultUI(const ResultData& data) :
	m_data(data)
{
}

void ResultUI::Update()
{
	if (IsFinished()) return;
	m_frame++;
}

void ResultUI::Draw() const
{
	DrawHeader();
	DrawRecords();
}

void ResultUI::Skip()
{
	m_frame = kFinishFrame;
}

bool ResultUI::IsFinished() const
{
	return m_frame >= kFinishFrame;
}

void ResultUI::DrawHeader() const
{
	const float rate = GetRate(m_frame, kHeaderFadeFrame);
	const unsigned int color = m_data.isClear ? kClearColor : kGameOverColor;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	DrawCenterText(kHeaderCenterY, m_data.isClear ? kClearText : kGameOverText, color, kHeaderFontKey);
	DrawCenterText(kStageNameCenterY, L"ステージ" + std::to_wstring(m_data.stage), kTextColor, kTextFontKey);

	// 戦績の枠も見出しと一緒に出す
	const int left = kCenterX - kPanelWidth / 2;
	const int right = kCenterX + kPanelWidth / 2;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kPanelAlpha * rate));
	DrawBox(left, kPanelTop, right, kPanelBottom, kPanelColor, true);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	for (int i = 0; i < kPanelThickness; i++)
	{
		DrawBox(left + i, kPanelTop + i, right - i, kPanelBottom - i, color, false);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void ResultUI::DrawRecords() const
{
	struct Record
	{
		const wchar_t* name;
		int value;
		bool isTime;	// true:「分:秒」で表示する
	};
	const Record records[kRecordNum] = {
		{ m_data.isClear ? L"クリアタイム" : L"プレイ時間", m_data.playFrame, true },
		{ L"倒した敵の数", m_data.defeatNum, false },
		{ L"攻撃を受けた回数", m_data.damagedNum, false }
	};

	const int font = ResourceManager::GetInstance().GetFont(kTextFontKey)->GetHandle();
	const int left = kCenterX - kPanelWidth / 2 + kRecordPaddingX;
	const int right = kCenterX + kPanelWidth / 2 - kRecordPaddingX;

	for (int i = 0; i < kRecordNum; i++)
	{
		// この行が出始めてからのフレーム数
		const int frame = m_frame - kHeaderFadeFrame - kRecordDelayFrame * i;
		if (frame <= 0) break;

		// 0から本当の値まで数え上げる
		const int value = static_cast<int>(records[i].value * GetRate(frame, kCountUpFrame));
		const std::wstring valueText = records[i].isTime ? MakeTimeText(value) : std::to_wstring(value);

		// 項目名は左揃え、値は右揃え
		const int y = kRecordCenterY + kRecordInterval * i - GetFontSizeToHandle(font) / 2;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * GetRate(frame, kRecordFadeFrame)));
		DrawStringToHandle(left, y, records[i].name, kTextColor, font);
		DrawStringToHandle(right - GetTextWidth(valueText, font), y, valueText.c_str(), kTextColor, font);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
