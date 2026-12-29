#include "DamageNumberUI.h"
#include "DxLib.h"
#include "Resource/ResourceManager.h"
#include "Resource/Font.h"
#include <string>

namespace
{
	// 敵のHPバーより手前、プレイヤーの情報より奥に描画する
	constexpr int kLayer = 1;

	constexpr const wchar_t* kFontKey = L"MainFont30";

	// 表示するフレーム数
	constexpr int kLifeFrame = 45;
	// 薄くなり始めるフレーム
	constexpr int kFadeStartFrame = 25;
	// 消えるまでに浮かび上がる高さ(ピクセル)
	constexpr float kRiseHeight = 60.0f;
	// 横にずらす量の最大値(ピクセル)
	constexpr int kMaxOffsetX = 25;

	// 通常の数字の拡大率
	constexpr float kNormalScale = 1.0f;
	// 弱点とクリティカルの数字の拡大率
	constexpr float kEmphasisScale = 1.4f;

	constexpr unsigned int kShadowColor = 0x000000;
	// 影をずらす量(ピクセル)
	constexpr float kShadowOffset = 2.0f;

	// 種類ごとの見た目
	struct Style
	{
		unsigned int color;
		float scale;
	};

	Style GetStyle(DamageNumberUI::Type type)
	{
		switch (type)
		{
		case DamageNumberUI::Type::NotHacked:	return { 0xaaaaaa, kNormalScale };
		case DamageNumberUI::Type::WeakPoint:	return { 0xffff00, kEmphasisScale };
		case DamageNumberUI::Type::Hack:		return { 0x66ddff, kNormalScale };
		case DamageNumberUI::Type::Critical:	return { 0xff4444, kEmphasisScale };
		default:								return { 0xffffff, kNormalScale };
		}
	}
}

DamageNumberUI::DamageNumberUI(int damage, const Vector3& worldPos, Type type) :
	UIBase(kLayer),
	m_damage(damage),
	m_worldPos(worldPos),
	m_type(type),
	m_offsetX(GetRand(kMaxOffsetX * 2) - kMaxOffsetX)
{
}

DamageNumberUI::~DamageNumberUI()
{
}

void DamageNumberUI::Init()
{
}

void DamageNumberUI::Update()
{
	// スロー中でも読みやすいように、タイムスケールの影響は受けない
	m_frame++;
}

void DamageNumberUI::Draw()
{
	// カメラに映らない位置なら描画しない
	if (CheckCameraViewClip(m_worldPos)) return;

	const Style style = GetStyle(m_type);
	const int font = ResourceManager::GetInstance().GetFont(kFontKey)->GetHandle();
	const std::wstring text = std::to_wstring(m_damage);

	// 最初は速く、だんだんゆっくり浮かび上がらせる
	const float rate = static_cast<float>(m_frame) / kLifeFrame;
	const float rise = kRiseHeight * (1.0f - (1.0f - rate) * (1.0f - rate));

	// 数字の中心が表示位置に来るようにする
	const Vector3 screenPos = Vector3::FromDxLib(ConvWorldPosToScreenPos(m_worldPos));
	const int width = GetDrawExtendStringWidthToHandle(style.scale, text.c_str(), static_cast<int>(text.size()), font);
	const float height = GetFontSizeToHandle(font) * style.scale;
	const float x = screenPos.x + m_offsetX - width * 0.5f;
	const float y = screenPos.y - rise - height * 0.5f;

	// 後半は徐々に薄くする
	int alpha = 255;
	if (m_frame > kFadeStartFrame)
	{
		alpha = 255 * (kLifeFrame - m_frame) / (kLifeFrame - kFadeStartFrame);
	}

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawExtendStringFToHandle(x + kShadowOffset, y + kShadowOffset, style.scale, style.scale, text.c_str(), kShadowColor, font);
	DrawExtendStringFToHandle(x, y, style.scale, style.scale, text.c_str(), style.color, font);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

bool DamageNumberUI::IsEnd() const
{
	return m_frame >= kLifeFrame;
}
