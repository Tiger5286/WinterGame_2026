#include "CameraStateFree.h"
#include "../Camera.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include "Components/Transform.h"
#include "System/PadInput.h"
#include "Utility/MyLib.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float kAimFov = DX_PI_F / 180 * 30;

	constexpr float kSensitivity = DX_PI_F / 60;
	constexpr float kAimSensitivity = DX_PI_F / 180;

	constexpr float kRotXLimitAim = DX_PI_F / 4;

	// 反動を向きに反映する割合と、毎フレームの減衰率
	constexpr float kRecoilRate = 0.4f;

	// エイムアシストの数値
	// 敵への向きとの差が何度以下なら感度を下げるか					// 5度以下
	const float kAimAssistFrictionAngle = std::cosf(DX_PI_F / 180.0f * 5.0f);
	// 感度を何倍にするか
	constexpr float kAimAssistSensitivity = 0.3f;

	// 敵への向きとの差が何度以下なら吸いつくか						 // 10度以下
	const float kAimAssistMagnetismAngle = std::cosf(DX_PI_F / 180.0f * 10.0f);
	// 吸いつくときの補正の強さ(1.0fで完全に吸いつく)
	constexpr float kAimAssistMagnetismStrength = 0.04f;
}

CameraStateFree::CameraStateFree(Camera& camera) :
	CameraState(camera)
{
}

CameraStateFree::~CameraStateFree()
{
}

void CameraStateFree::Enter()
{
	m_sensitivity = kSensitivity;
}

void CameraStateFree::Update()
{
	// 入力を反映
	Control();
	// 反動の数値を実際の向きに反映
	ApplyRecoil();

	// エイム中は上下の向きをさらに制限する
	if (GetPlayer()->IsAim())
	{
		Transform& transform = m_owner.GetTransform();
		transform.rot.x = std::clamp(transform.rot.x, -kRotXLimitAim, kRotXLimitAim);
	}

	UpdateFov();
}

void CameraStateFree::Exit()
{
}

void CameraStateFree::Control()
{
	Transform& transform = m_owner.GetTransform();
	Vector2 stick = PadInput::GetInstance().GetStickInput(PadInput::LR::Right);
	m_sensitivity = kSensitivity;
	if (GetPlayer()->IsAim())
	{
		m_sensitivity = kAimSensitivity;
	}
	AimFriction();
	AimMagnetism();
	transform.rot.y += stick.x * m_sensitivity;
	transform.rot.x += -stick.y * m_sensitivity;
}

void CameraStateFree::AimFriction()
{
	// エイムアシストの処理
	// ターゲットが設定されていなければ処理しない
	const auto& targetObjectPos = GetTargetObjectPos();
	if (!targetObjectPos) return;

	Transform& transform = m_owner.GetTransform();
	// ターゲットの方向を計算
	Vector3 toTarget = targetObjectPos.value() - transform.pos;
	toTarget.Normalize();
	// カメラの向きのベクトルを計算
	Vector3 cameraDir = m_owner.GetCameraTargetPos() - transform.pos;
	cameraDir.Normalize();

	// 2つのベクトルの角度を計算
	float dot = cameraDir.Dot(toTarget);
	if (dot > kAimAssistFrictionAngle)
	{
		// 角度が一定以下なら感度を下げる
		m_sensitivity *= kAimAssistSensitivity;
	}
}

void CameraStateFree::AimMagnetism()
{
	// エイムアシストの処理
	// ターゲットが設定されていなければ処理しない
	const auto& targetObjectPos = GetTargetObjectPos();
	if (!targetObjectPos) return;

	Transform& transform = m_owner.GetTransform();
	// ターゲットの方向を計算
	Vector3 toTarget = targetObjectPos.value() - transform.pos;
	toTarget.Normalize();

	// 水平の向きを計算
	float rotY = toTarget.Angle() + DX_PI_F;
	// 上下の向きを計算
	Vector2 toTargetXZ = Vector2(toTarget.x, toTarget.z);
	float rotX = -atan2f(toTarget.y, toTargetXZ.Length());

	// カメラの向きのベクトルを計算
	Vector3 cameraDir = m_owner.GetCameraTargetPos() - transform.pos;
	cameraDir.Normalize();
	// 2つのベクトルの角度を計算
	float dot = cameraDir.Dot(toTarget);
	if (dot > kAimAssistMagnetismAngle)
	{
		// 角度が一定以下なら吸いつく
		float diffY = MyLib::GetAngleDiff(transform.rot.y, rotY);
		float diffX = MyLib::GetAngleDiff(transform.rot.x, rotX);

		transform.rot.y -= diffY * kAimAssistMagnetismStrength;
		transform.rot.x -= diffX * kAimAssistMagnetismStrength;
	}
}

void CameraStateFree::ApplyRecoil()
{
	Transform& transform = m_owner.GetTransform();
	Vector2& recoil = GetRecoil();
	transform.rot.x += recoil.x * kRecoilRate;
	transform.rot.y += recoil.y * kRecoilRate;
	recoil *= kRecoilRate;
}

void CameraStateFree::UpdateFov()
{
	// エイム時に視野角を狭める
	if (GetPlayer()->IsAim())
	{
		SetFov(std::lerp(GetFov(), kAimFov, 0.15f));
	}
	else
	{
		SetFov(std::lerp(GetFov(), Camera::kDefaultFov, 0.05f));
	}
}
