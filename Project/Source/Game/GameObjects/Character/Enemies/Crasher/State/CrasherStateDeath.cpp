#include "CrasherStateDeath.h"
#include "../Crasher.h"
#include "Components/Physics.h"
#include "Components/Hackable.h"
#include "Components/Collider/CapsuleCollider.h"
#include "Components/Animator/SimpleAnimator.h"
#include "Components/Transform.h"
#include "System/EffectManager.h"

CrasherStateDeath::CrasherStateDeath(Crasher& crasher) :
	CrasherState(crasher)
{
}

CrasherStateDeath::~CrasherStateDeath()
{
}

void CrasherStateDeath::Enter()
{
	auto physics = m_owner.GetComponent<Physics>();
	physics->m_accel = Vector3::Zero();
	physics->m_vel = Vector3::Zero();
	// コンポーネントは削除せず無効化する(削除すると参照している箇所が壊れるため)
	m_owner.GetComponent<Hackable>()->SetEnable(false);			// ハッキング対象から外す
	m_owner.GetComponent<CapsuleCollider>()->SetEnable(false);	// プレイヤーがすり抜けられるようにする

	m_owner.GetComponent<SimpleAnimator>()->Play(L"Crasher|Death", 0.5f, false);
}

void CrasherStateDeath::Update()
{
	if (m_owner.GetComponent<SimpleAnimator>()->IsEnd())
	{
		DropSpecialNode();
		Die();
		EffectManager::GetInstance().PlayEffect(L"Explosion", m_owner.GetTransform().pos);
	}
}

void CrasherStateDeath::Exit()
{
}
