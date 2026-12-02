#include "CrasherStateMove.h"
#include "../Crasher.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include "Components/Transform.h"
#include <cmath>
#include "Utility/MyLib.h"
#include <algorithm>
#include "Components/Physics.h"
#include "Components/Animator/SimpleAnimator.h"

namespace
{
	constexpr float kRotSpeed = 0.01f;	// ラジアン

	constexpr float kMoveSpeed = 1.0f;
}

CrasherStateMove::CrasherStateMove(Crasher& crasher) :
	CrasherState(crasher)
{
}

CrasherStateMove::~CrasherStateMove()
{
}

void CrasherStateMove::Enter()
{
	m_owner.GetComponent<SimpleAnimator>()->Play(L"Crasher|Walk");
}

void CrasherStateMove::Update()
{
	// 自身の向きを少しずつプレイヤーの方向に向ける
	// プレイヤーへのベクトル
	Vector3 toPlayer = GetPlayer()->GetTransform().pos - m_owner.GetTransform().pos;
	float toPlayerRotY = toPlayer.Angle();
	// 自身の向き
	float myRotY = m_owner.GetTransform().rot.y;

	float angleDif = MyLib::GetAngleDiff(toPlayerRotY, myRotY);

	m_owner.GetTransform().rot.y += std::clamp(angleDif, -kRotSpeed * m_owner.GetTimeScale(), kRotSpeed * m_owner.GetTimeScale());

	// 前進
	Vector3 moveDir = Vector3::AngleToVector(m_owner.GetTransform().rot.y);
	m_owner.GetComponent<Physics>()->m_vel = moveDir * kMoveSpeed;
}

void CrasherStateMove::Exit()
{
}

#ifdef _DEBUG
void CrasherStateMove::Draw()
{
	Vector3 rotVec = Vector3::AngleToVector(m_owner.GetTransform().rot.y);

	Vector3 start = m_owner.GetTransform().pos;
	Vector3 end = start + rotVec * 100.0f;
	Vector3::Draw(start, end);
}
#endif