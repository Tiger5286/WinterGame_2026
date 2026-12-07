#include "MutantStateAppear.h"
#include "../Mutant.h"
#include "MutantStateOrbit.h"
#include "Components/Physics.h"
#include "Components/State/StateMachine.h"
#include "Components/Animator/Animator.h"

namespace
{
	// 登場演出の時間
	constexpr int kAppearTime = 60;
}

MutantStateAppear::MutantStateAppear(Mutant& mutant) :
	MutantState(mutant)
{
}

MutantStateAppear::~MutantStateAppear()
{
}

void MutantStateAppear::Enter()
{
	m_owner.GetComponent<Physics>()->m_accel = Vector3::Zero();
	m_owner.GetComponent<Animator>()->Play(L"Mutant|Idle");
	m_appearTime = 0.0f;
}

void MutantStateAppear::Update()
{
	RotToPlayer();
	m_appearTime += m_owner.GetTimeScale();

	// 登場演出が終わったらプレイヤーの周りをまわる
	if (m_appearTime > kAppearTime)
	{
		m_owner.GetComponent<StateMachine<Mutant>>()->ChangeState(std::make_unique<MutantStateOrbit>(m_owner));
		return;
	}
}

void MutantStateAppear::Exit()
{
}