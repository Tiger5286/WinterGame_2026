#include "CrasherStateMove.h"
#include "../Crasher.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include "Components/Transform.h"
#include <cmath>
#include "Utility/MyLib.h"
#include <algorithm>
#include "Components/Physics.h"
#include "Components/Animator/SimpleAnimator.h"
#include "Components/State/StateMachine.h"
#include "CrasherStateAttack.h"

namespace
{
	constexpr float kRotSpeed = 0.01f;	// ラジアン

	constexpr float kMoveSpeed = 1.0f;

	// 攻撃に移る範囲
	constexpr float kAttackRange = 400.0f;	// 距離
	constexpr float kAttackFanAngle = 45.0f * (DX_PI_F / 180.0f);	// 扇形の角度(ラジアン)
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

	// プレイヤーが攻撃範囲に入ったら攻撃ステートに遷移する
	if (toPlayer.SquaredLength() <= kAttackRange * kAttackRange)
	{
		if (std::abs(angleDif) <= kAttackFanAngle)
		{
			m_owner.GetComponent<StateMachine<Crasher>>()->ChangeState(std::make_unique<CrasherStateAttack>(m_owner));
			return;
		}
	}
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

	MyLib::DrawFan3D(m_owner.GetTransform().pos, m_owner.GetTransform().rot.y, kAttackFanAngle, kAttackRange, 16, 0xff0000);
}
#endif