#include "MutantState.h"
#include "../Mutant.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include "Components/Transform.h"
#include "Resource/Model.h"
#include <cassert>

MutantState::MutantState(Mutant& mutant) :
	State(mutant)
{
}

MutantState::~MutantState()
{
}

std::shared_ptr<Player> MutantState::GetPlayer() const
{
	return m_owner.m_pPlayer.lock();
}

std::shared_ptr<GameObjectManager> MutantState::GetGameObjectManager() const
{
	return m_owner.m_pGameObjectManager.lock();
}

Vector3 MutantState::GetStageCenter() const
{
	return m_owner.GetStageCenter();
}

float MutantState::GetStageRadius() const
{
	return m_owner.GetStageRadius();
}

void MutantState::Die()
{
	m_owner.m_isDead = true;
}

void MutantState::RotToPlayer()
{
	m_owner.RotToPlayer();
}

void MutantState::ChangeAttackStateRandom()
{
	auto selectedType = m_owner.SelectAttackType();
	m_owner.ChangeAttackState(selectedType);
}

Vector3 MutantState::GetToPlayerXZ() const
{
	Vector3 playerPosXZ = GetPlayer()->GetComponent<Transform>()->pos;
	playerPosXZ.y = 0.0f;
	Vector3 thisPosXZ = m_owner.GetComponent<Transform>()->pos;
	thisPosXZ.y = 0.0f;
	return playerPosXZ - thisPosXZ;
}

Vector3 MutantState::GetFramePos(const wchar_t* frameName) const
{
	const int modelHandle = m_owner.m_pModel->GetHandle();
	const int frameIndex = MV1SearchFrame(modelHandle, frameName);
	assert(frameIndex >= 0 && "MutantState::GetFramePos() : フレームが見つかりませんでした");
	return Vector3::FromDxLib(MV1GetFramePosition(modelHandle, frameIndex));
}