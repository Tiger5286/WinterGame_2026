#include "CrasherStateDeath.h"
#include "../Crasher.h"
#include "Components/Physics.h"
#include "Components/Hackable.h"
#include "Components/Collider/CapsuleCollider.h"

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
}

void CrasherStateDeath::Update()
{
	// TODO : 死亡アニメーションができたら、終わるのを待ってから消す
	DropSpecialNode();
	Die();
}

void CrasherStateDeath::Exit()
{
}
