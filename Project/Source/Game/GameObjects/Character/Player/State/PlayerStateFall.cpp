#include "PlayerStateFall.h"
#include "PlayerStateLand.h"
#include "../Player.h"
#include "Components/Physics.h"
#include "Components/State/StateMachine.h"
#include "System/PadInput.h"
#include "PlayerStateHover.h"
#include "PlayerStateDodge.h"

PlayerStateFall::PlayerStateFall(Player& player) :
	PlayerState(player)
{
}

void PlayerStateFall::Enter()
{
	m_owner.GetComponent<Physics>()->SetDrag(1.0f);
}

void PlayerStateFall::Update()
{
	// 移動処理
	// 状態によって最高速度と加速度を設定
	float maxSpeed = kMaxJogSpeed;
	float accel = kJogAccel;
	if (IsRun())
	{
		maxSpeed = kMaxRunSpeed;
		accel = kRunAccel;
	}
	UpdateMove(accel, maxSpeed);

	// 着地したら着地ステートに遷移する
	if (m_owner.GetComponent<Physics>()->IsGrounded())
	{
		m_owner.GetComponent<Physics>()->SetDrag(Physics::kDefaultDrag);
		m_owner.GetComponent<StateMachine<Player>>()->ChangeState(std::make_unique<PlayerStateLand>(m_owner));
		return;
	}

	// エイムしている、もしくはジャンプボタンが押されている場合はホバーする
	if (IsAim() || PadInput::GetInstance().IsPressed(XINPUT_BUTTON_A))
	{
		if (ChangeStateHover()) return;
	}

	// RBで回避
	if (PadInput::GetInstance().IsTriggerd(XINPUT_BUTTON_RIGHT_SHOULDER))
	{
		if (ChangeStateDodge()) return;
	}
}

void PlayerStateFall::Exit()
{
}

PlayerStateFall::ID PlayerStateFall::GetID() const
{
	return ID::Fall;
}
