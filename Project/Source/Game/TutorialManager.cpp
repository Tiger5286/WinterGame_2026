#include "TutorialManager.h"
#include <cassert>
#include <unordered_map>
#include "Components/Physics.h"
#include "Game/GameObjects/Character/Player/State/PlayerState.h"
#include "Game/UI/TutorialUI.h"
#include "System/PadInput.h"
#include "System/UIManager.h"
#include "Utility/MyLib.h"

namespace
{
	// csvに書く名前と操作の対応
	const std::unordered_map<std::wstring, Player::Ability> kAbilityMap = {
		{ L"Move", Player::Ability::Move },
		{ L"Dash", Player::Ability::Dash },
		{ L"Jump", Player::Ability::Jump },
		{ L"Hover", Player::Ability::Hover },
		{ L"Dodge", Player::Ability::Dodge },
		{ L"Aim", Player::Ability::Aim },
		{ L"Shoot", Player::Ability::Shoot },
		{ L"Hack", Player::Ability::Hack },
	};

	// 達成してから次の手順に進むまでのフレーム数
	constexpr int kClearFrame = 50;

	// 動いているとみなす速さ
	constexpr float kMinMoveSpeed = 1.0f;

	void SetAllAbilityEnable(Player& player, bool isEnable)
	{
		for (const auto& [name, ability] : kAbilityMap)
		{
			player.SetAbilityEnable(ability, isEnable);
		}
	}

	// 列が足りないときは空文字を返す(csvの行末の空欄は読み込み時に消えるため)
	std::wstring GetCell(const std::vector<std::wstring>& row, size_t index)
	{
		return index < row.size() ? row[index] : std::wstring();
	}
}

TutorialManager::TutorialManager()
{
}

TutorialManager::~TutorialManager()
{
}

// unlock, condition, count, button, text, subText
void TutorialManager::Load(const std::wstring& stepFilePath)
{
	const std::unordered_map<std::wstring, Condition> conditionMap = {
		{ L"Move", Condition::Move },
		{ L"Camera", Condition::Camera },
		{ L"Dash", Condition::Dash },
	};

	m_steps.clear();
	for (const auto& row : MyLib::LoadCSV(stepFilePath))
	{
		Step step;

		const std::wstring unlock = GetCell(row, 0);
		if (!unlock.empty())
		{
			auto it = kAbilityMap.find(unlock);
			if (it == kAbilityMap.end())
			{
				assert(false && "TutorialManager::Load() : 解禁する操作の名前が不正です");
				continue;
			}
			step.unlock = it->second;
		}

		auto it = conditionMap.find(GetCell(row, 1));
		if (it == conditionMap.end())
		{
			assert(false && "TutorialManager::Load() : 達成条件の名前が不正です");
			continue;
		}
		step.condition = it->second;
		step.count = std::stoi(GetCell(row, 2));
		step.button = GetCell(row, 3);
		step.text = GetCell(row, 4);
		step.subText = GetCell(row, 5);
		m_steps.push_back(step);
	}
}

void TutorialManager::Init(const std::shared_ptr<Player>& pPlayer)
{
	m_pPlayer = pPlayer;
	SetAllAbilityEnable(*pPlayer, false);

	m_pUI = std::make_shared<TutorialUI>();
	UIManager::GetInstance().AddUI(m_pUI);

	StartStep(0);
}

void TutorialManager::Update()
{
	// 全部の手順が終わっていたら何もしない
	if (m_stepIndex >= static_cast<int>(m_steps.size())) return;

	const Step& step = m_steps[m_stepIndex];
	if (m_count < step.count)
	{
		if (IsConditionMet(step.condition)) m_count++;
		m_pUI->SetRate(static_cast<float>(m_count) / step.count);
		return;
	}

	// 達成したことが伝わるように、少し待ってから次に進む
	m_clearFrame++;
	if (m_clearFrame >= kClearFrame)
	{
		StartStep(m_stepIndex + 1);
	}
}

void TutorialManager::StartStep(int index)
{
	m_stepIndex = index;
	m_count = 0;
	m_clearFrame = 0;

	auto pPlayer = m_pPlayer.lock();
	if (index >= static_cast<int>(m_steps.size()))
	{
		// 教えることがなくなったら、すべての操作をできるようにする
		if (pPlayer) SetAllAbilityEnable(*pPlayer, true);
		m_pUI->SetIsVisible(false);
		return;
	}

	const Step& step = m_steps[index];
	if (pPlayer && step.unlock)
	{
		pPlayer->SetAbilityEnable(*step.unlock, true);
	}
	m_pUI->SetStep(step.button, step.text, step.subText);
}

bool TutorialManager::IsConditionMet(Condition condition) const
{
	auto pPlayer = m_pPlayer.lock();
	if (!pPlayer) return false;

	const float squaredSpeed = pPlayer->GetComponent<Physics>()->GetSquaredMoveSpeed();
	switch (condition)
	{
	case Condition::Move:
		return squaredSpeed > kMinMoveSpeed * kMinMoveSpeed;
	case Condition::Camera:
		return PadInput::GetInstance().GetStickInput(PadInput::LR::Right).SquaredLength() > 0.0f;
	case Condition::Dash:
		// 切り替えただけでなく、実際に歩きより速く走っているか
		return pPlayer->IsRun() && squaredSpeed > PlayerState::kMaxJogSpeed * PlayerState::kMaxJogSpeed;
	}
	return false;
}
