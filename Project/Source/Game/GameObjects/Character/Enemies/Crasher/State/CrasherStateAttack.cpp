#include "CrasherStateAttack.h"
#include "../Crasher.h"
#include "Components/Animator/SimpleAnimator.h"
#include "Components/State/StateMachine.h"
#include "CrasherStateMove.h"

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
	if (m_pAnimator->IsEnd())
	{
		m_owner.GetComponent<StateMachine<Crasher>>()->ChangeState(std::make_unique<CrasherStateMove>(m_owner));
		return;
	}
}

void CrasherStateAttack::Exit()
{

}
