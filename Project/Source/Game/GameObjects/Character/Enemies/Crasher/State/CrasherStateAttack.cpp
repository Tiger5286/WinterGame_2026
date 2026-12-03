#include "CrasherStateAttack.h"
#include "../Crasher.h"
#include "Components/Animator/SimpleAnimator.h"
#include "Components/State/StateMachine.h"
#include "CrasherStateMove.h"
#include "Game/GameObjects/Attack.h"
#include "Utility/Matrix4x4.h"
#include "Components/Transform.h"
#include "System/ServiceLocator.h"
#include "Utility/MyLib.h"

namespace
{
	constexpr int kColStartFrame = 70 * 2;
	constexpr int kColEndFrame = 75 * 2;

	constexpr float kAttackRadius = 200.0f;

	const Vector3 kAttackOffset = { 0.0f,0.0f,-200.0f };
}

CrasherStateAttack::CrasherStateAttack(Crasher& crasher) :
	CrasherState(crasher)
{
}

CrasherStateAttack::~CrasherStateAttack()
{
}

void CrasherStateAttack::Enter()
{
	m_pAnimator = m_owner.GetComponent<SimpleAnimator>();
	m_pAnimator->Play(L"Crasher|Attack", 0.5f, false);
}

void CrasherStateAttack::Update()
{
	m_prevFrameCount = m_frameCount;
	const float ts = m_owner.GetTimeScale();
	m_frameCount += ts;

	if (MyLib::CheckFrameTriggered(m_frameCount,m_prevFrameCount,kColStartFrame))
	{
		m_pAtk = std::make_shared<Attack>();
		CollisionManager::AttackInfo info = {
			.damage = 100
		};
		Attack::Data data = {
			.info = info,
			.colRadius = kAttackRadius,
			.hitObjTag = GameObject::Tag::Player
		};
		m_pAtk->SetData(data);
		m_pAtk->Init();

		auto transform = m_owner.GetComponent<Transform>();
		m_pAtk->GetComponent<Transform>()->pos = kAttackOffset * Matrix4x4::GetRotY(transform->rot.y) + transform->pos;

		ServiceLocator::GetInstance().GetCollisionManager().Register(m_pAtk);
	}
	if (MyLib::CheckFrameTriggered(m_frameCount, m_prevFrameCount, kColEndFrame))
	{
		m_pAtk = nullptr;
	}

	if (m_pAnimator->IsEnd())
	{
		m_owner.GetComponent<StateMachine<Crasher>>()->ChangeState(std::make_unique<CrasherStateMove>(m_owner));
		return;
	}
}

void CrasherStateAttack::Exit()
{

}

void CrasherStateAttack::Draw()
{
#ifdef _DEBUG
	if (m_pAtk)
	{
		m_pAtk->Draw();
	}
#endif
}
