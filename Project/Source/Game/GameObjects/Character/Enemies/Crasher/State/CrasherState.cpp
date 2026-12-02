#include "CrasherState.h"
#include "../Crasher.h"

CrasherState::CrasherState(Crasher& crasher) :
	State(crasher)
{
}

CrasherState::~CrasherState()
{
}

std::shared_ptr<Player> CrasherState::GetPlayer() const
{
	return m_owner.m_pPlayer.lock();
}

void CrasherState::Die()
{
	m_owner.m_isDead = true;
}

void CrasherState::DropSpecialNode()
{
	m_owner.DropSpecialNode();
}
