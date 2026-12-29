#include "TutorialManager.h"
#include <cassert>
#include <unordered_map>
#include "Components/Physics.h"
#include "Components/Transform.h"
#include "Game/GameObjects/Camera/Camera.h"
#include "Game/GameObjects/Character/Player/State/PlayerState.h"
#include "Game/UI/TutorialUI.h"
#include "System/EventManager.h"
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

	// この高さより下に行ったら、落下したとみなす
	constexpr float kFallPosY = -500.0f;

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

void TutorialManager::Load(const std::wstring& stepFilePath, const std::wstring& partFilePath)
{
	LoadStep(stepFilePath);
	LoadPart(partFilePath);
}

// part, unlock, condition, count, eventName, button, text, subText
void TutorialManager::LoadStep(const std::wstring& filePath)
{
	const std::unordered_map<std::wstring, Condition> conditionMap = {
		{ L"Move", Condition::Move },
		{ L"Camera", Condition::Camera },
		{ L"Dash", Condition::Dash },
		{ L"Aim", Condition::Aim },
		{ L"Event", Condition::Event },
		{ L"Dodge", Condition::Dodge },
		{ L"Wait", Condition::Wait },
	};

	m_steps.clear();
	for (const auto& row : MyLib::LoadCSV(filePath))
	{
		Step step;

		step.part = std::stoi(GetCell(row, 0));
		const std::wstring unlock = GetCell(row, 1);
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

		auto it = conditionMap.find(GetCell(row, 2));
		if (it == conditionMap.end())
		{
			assert(false && "TutorialManager::Load() : 達成条件の名前が不正です");
			continue;
		}
		step.condition = it->second;
		step.count = std::stoi(GetCell(row, 3));
		step.eventName = GetCell(row, 4);
		step.button = GetCell(row, 5);
		step.text = GetCell(row, 6);
		step.subText = GetCell(row, 7);
		m_steps.push_back(step);
	}
}

// part, x, y, z, angle(degree)
void TutorialManager::LoadPart(const std::wstring& filePath)
{
	m_parts.clear();
	for (const auto& row : MyLib::LoadCSV(filePath))
	{
		Part part;
		part.pos = MyLib::ReadVector3(row, 1);
		part.angle = MyLib::DegreeToRadian(std::stof(row[4]));
		m_parts[std::stoi(row[0])] = part;
	}
}

void TutorialManager::Init(const std::shared_ptr<Player>& pPlayer, const std::shared_ptr<Camera>& pCamera, int startPart)
{
	m_pPlayer = pPlayer;
	m_pCamera = pCamera;
	SetAllAbilityEnable(*pPlayer, false);

	m_pUI = std::make_shared<TutorialUI>();
	UIManager::GetInstance().AddUI(m_pUI);

	// 手順の条件になっているイベントが起きた回数を数える
	for (const Step& step : m_steps)
	{
		if (step.condition != Condition::Event) continue;
		// 同じイベントを二重に数えないように、最初の1回だけ登録する
		if (!m_eventCounts.emplace(step.eventName, 0).second) continue;
		EventManager::GetInstance().Register(step.eventName,
			[this, name = step.eventName]() { m_eventCounts[name]++; }, shared_from_this());
	}

	EventManager::GetInstance().Register(L"WalkerAttackStart", [this]() { OnEnemyAttackStart(); }, shared_from_this());
	EventManager::GetInstance().Register(L"WalkerAttackEnd", [this]() { OnEnemyAttackEnd(); }, shared_from_this());

	// 前のパートで教えた操作は、最初からできるようにする
	int startIndex = 0;
	while (startIndex < static_cast<int>(m_steps.size()) && m_steps[startIndex].part < startPart)
	{
		const Step& step = m_steps[startIndex];
		if (step.unlock) pPlayer->SetAbilityEnable(*step.unlock, true);
		startIndex++;
	}

	m_part = startPart;
	ReturnToPartStart();
	StartStep(startIndex);
}

void TutorialManager::Update()
{
	auto pPlayer = m_pPlayer.lock();
	if (pPlayer && pPlayer->GetComponent<Transform>()->pos.y < kFallPosY)
	{
		ReturnToPartStart();
	}
	UpdateDodgeCheck();

	// 全部の手順が終わっていたら何もしない
	if (m_isCompleted || m_stepIndex >= static_cast<int>(m_steps.size())) return;

	const Step& step = m_steps[m_stepIndex];
	if (m_count < step.count)
	{
		if (step.condition == Condition::Event)
		{
			m_count = m_eventCounts[step.eventName];
		}
		else if (IsConditionMet(step))
		{
			m_count++;
		}
		// 知らせるだけの手順では、達成度を出さない
		if (step.condition != Condition::Wait)
		{
			m_pUI->SetRate(static_cast<float>(m_count) / step.count);
		}
		return;
	}
	if (step.condition == Condition::Wait)
	{
		StartStep(m_stepIndex + 1);
		return;
	}

	// 達成したことが伝わるように、少し待ってから次に進む
	m_clearFrame++;
	if (m_clearFrame >= kClearFrame)
	{
		StartStep(m_stepIndex + 1);
	}
}

void TutorialManager::OnEnemyAttackStart()
{
	auto pPlayer = m_pPlayer.lock();
	if (!pPlayer) return;

	m_isEnemyAttacking = true;
	m_isDodged = false;
	m_startDamagedNum = pPlayer->GetDamagedNum();
}

void TutorialManager::UpdateDodgeCheck()
{
	auto pPlayer = m_pPlayer.lock();
	if (m_isEnemyAttacking && pPlayer && pPlayer->IsDodging())
	{
		m_isDodged = true;
	}
}

void TutorialManager::OnEnemyAttackEnd()
{
	m_isEnemyAttacking = false;

	auto pPlayer = m_pPlayer.lock();
	if (pPlayer && m_isDodged && pPlayer->GetDamagedNum() == m_startDamagedNum)
	{
		m_isDodgeSuccess = true;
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
	m_part = step.part;
	if (pPlayer && step.unlock)
	{
		pPlayer->SetAbilityEnable(*step.unlock, true);
	}
	m_pUI->SetStep(step.button, step.text, step.subText);
}

void TutorialManager::Complete()
{
	m_isCompleted = true;
	m_pUI->SetComplete();
}

void TutorialManager::ReturnToPartStart()
{
	auto pPlayer = m_pPlayer.lock();
	auto pCamera = m_pCamera.lock();
	auto it = m_parts.find(m_part);
	if (!pPlayer || !pCamera || it == m_parts.end())
	{
		assert(false && "TutorialManager::ReturnToPartStart() : 開始位置に戻せません");
		return;
	}

	const Part& part = it->second;
	pPlayer->Warp(part.pos, part.angle);
	// プレイヤーを背中側から見るためにカメラの向きは180度回す
	auto cameraTransform = pCamera->GetComponent<Transform>();
	cameraTransform->rot.x = 0.0f;
	cameraTransform->rot.y = DX_PI_F + part.angle;
}

bool TutorialManager::IsConditionMet(const Step& step) const
{
	auto pPlayer = m_pPlayer.lock();
	if (!pPlayer) return false;

	const float squaredSpeed = pPlayer->GetComponent<Physics>()->GetSquaredMoveSpeed();
	switch (step.condition)
	{
	case Condition::Move:
		return squaredSpeed > kMinMoveSpeed * kMinMoveSpeed;
	case Condition::Camera:
		return PadInput::GetInstance().GetStickInput(PadInput::LR::Right).SquaredLength() > 0.0f;
	case Condition::Dash:
		// 切り替えただけでなく、実際に歩きより速く走っているか
		return pPlayer->IsRun() && squaredSpeed > PlayerState::kMaxJogSpeed * PlayerState::kMaxJogSpeed;
	case Condition::Aim:
		return pPlayer->IsAim();
	case Condition::Dodge:
		return m_isDodgeSuccess;
	case Condition::Wait:
		return true;
	}
	return false;
}
