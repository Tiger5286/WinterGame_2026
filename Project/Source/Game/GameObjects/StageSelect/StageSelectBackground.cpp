#include "StageSelectBackground.h"
#include "DxLib.h"
#include <algorithm>
#include <cmath>
#include "Game.h"
#include "Resource/ResourceManager.h"
#include "Resource/Model.h"

namespace
{
	// 真っ暗になるまで(明るくなるまで)のフレーム数
	constexpr int kBlackFrame = 15;

	// UIを見やすくするために、普段から背景を少し暗くしておく
	constexpr float kNormalAlpha = 100.0f;
	constexpr float kBlackAlpha = 255.0f;
}

StageSelectBackground::StageSelectBackground(const std::vector<std::wstring>& modelKeys) :
	m_modelKeys(modelKeys)
{
}

StageSelectBackground::~StageSelectBackground()
{
}

void StageSelectBackground::Init()
{
	for (const auto& key : m_modelKeys)
	{
		m_pModels.push_back(ResourceManager::GetInstance().DuplicateModel(key));
	}
}

void StageSelectBackground::Update()
{
	constexpr float kBlackPerFrame = 1.0f / kBlackFrame;

	if (m_showIndex != m_nextIndex)
	{
		// 暗くしていき、真っ暗になったらモデルを入れ替える
		m_blackRate += kBlackPerFrame;
		if (m_blackRate >= 1.0f)
		{
			m_blackRate = 1.0f;
			m_showIndex = m_nextIndex;
		}
	}
	else
	{
		m_blackRate = (std::max)(m_blackRate - kBlackPerFrame, 0.0f);
	}
}

void StageSelectBackground::Draw()
{
	m_pModels[m_showIndex]->Draw();

	const int alpha = static_cast<int>(std::lerp(kNormalAlpha, kBlackAlpha, m_blackRate));
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
