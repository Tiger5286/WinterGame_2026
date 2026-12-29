#include "PlayerState.h"
#include "../Player.h"
#include "Game/GameObjects/Camera/Camera.h"
#include "Components/Transform.h"
#include "Components/Physics.h"
#include "System/PadInput.h"
#include "Utility/Matrix4x4.h"
#include <cmath>

float PlayerState::GetCameraAngleY() const
{
	return m_owner.m_pCamera.lock()->GetComponent<Transform>()->rot.y;
}

float PlayerState::GetAngle() const
{
	return m_owner.m_angle;
}

float PlayerState::GetThruster() const
{
	return m_owner.m_thruster;
}

void PlayerState::SetAngle(float angle)
{
	m_owner.m_angle = angle;
}

bool PlayerState::IsRun() const
{
	return m_owner.m_isRun;
}

void PlayerState::SetIsRun(bool isRun)
{
	m_owner.m_isRun = isRun;
}

bool PlayerState::IsAim() const
{
	return m_owner.m_isAim;
}

Vector2 PlayerState::GetMoveInput() const
{
	if (!m_owner.m_isCanControl) return Vector2();
	if (!m_owner.IsAbilityEnable(Player::Ability::Move)) return Vector2();
	return PadInput::GetInstance().GetStickInput(PadInput::LR::Left);
}

bool PlayerState::IsPressedButton(int xInput) const
{
	if (!m_owner.m_isCanControl) return false;
	return PadInput::GetInstance().IsPressed(xInput);
}

bool PlayerState::IsTriggeredButton(int xInput) const
{
	if (!m_owner.m_isCanControl) return false;
	return PadInput::GetInstance().IsTriggerd(xInput);
}

bool PlayerState::IsTriggeredJump() const
{
	return m_owner.IsAbilityEnable(Player::Ability::Jump) && IsTriggeredButton(XINPUT_BUTTON_A);
}

bool PlayerState::IsTriggeredDash() const
{
	return m_owner.IsAbilityEnable(Player::Ability::Dash) && IsTriggeredButton(XINPUT_BUTTON_LEFT_THUMB);
}

void PlayerState::UpdateMove(float accel, float maxSpeed)
{
	auto physics = m_owner.GetComponent<Physics>();
	const Vector2 stick = GetMoveInput();

	// カメラの向きを基準に入力方向をワールド座標へ変換する。
	const Matrix4x4 cameraRot = Matrix4x4::GetRotY(GetCameraAngleY());
	Vector3 moveDirection(stick.x, 0.0f, stick.y);
	moveDirection *= cameraRot;

	physics->SetMaxSpeed(maxSpeed);

	// 入力がない場合もゼロを代入し、前の加速度を残さない。
	physics->m_accel.x = moveDirection.x * accel;
	physics->m_accel.z = moveDirection.z * accel;

	// 入力があるときだけプレイヤーの向きを変更する。
	if (moveDirection.SquaredLength() > 0.0f)	
	{
		const float angle = std::atan2(-moveDirection.z, moveDirection.x) - DX_PI_F / 2;
		SetAngle(angle);
	}
}

void PlayerState::Die()
{
	m_owner.m_isDead = true;
}

void PlayerState::UseThruster(float usedThruster)
{
	m_owner.UseThruster(usedThruster);
}

bool PlayerState::ChangeStateDodge()
{
	return m_owner.ChangeStateDodge();
}

bool PlayerState::ChangeStateHover()
{
	return m_owner.ChangeStateHover();
}