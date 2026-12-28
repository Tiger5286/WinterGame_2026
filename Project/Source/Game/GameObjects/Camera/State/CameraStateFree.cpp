#include "CameraStateFree.h"
#include "../Camera.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include "Components/Transform.h"
#include "System/PadInput.h"
#include "System/Settings.h"
#include "Utility/MyLib.h"
#include <algorithm>
#include <cmath>
#include "Utility/Matrix4x4.h"

namespace
{
	constexpr float kDefaultDist = 250.0f;
	const Vector3 kPosOffset = Vector3(70.0f, 170.0f, 0.0f);
	const Vector3 kAimPosOffset = Vector3(0.0f, 0.0f, 0.0f);

	constexpr float kAimFov = DX_PI_F / 180 * 30;

	constexpr float kSensitivity = DX_PI_F / 60;
	constexpr float kAimSensitivity = DX_PI_F / 180;

	constexpr float kRotXLimit = DX_PI_F / 2 - 0.01f;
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

	Transform& transform = m_owner.GetTransform();
	// エイム中は上下の向きをさらに制限する
	if (GetPlayer()->IsAim())
	{
		transform.rot.x = std::clamp(transform.rot.x, -kRotXLimitAim, kRotXLimitAim);
	}
	else	// エイムしていないときは通常の制限
	{
		transform.rot.x = std::clamp(transform.rot.x, -kRotXLimit, kRotXLimit);
	}

	UpdateFov();

	// ターゲット位置を計算
	SetCameraTargetPos(GetPlayer()->GetComponent<Transform>()->pos);

	// ベクトルを回転させて位置を求める
	Vector3 rootVec = Vector3(0, 0, -kDefaultDist);

	Matrix4x4 rotYMat = Matrix4x4::GetRotY(transform.rot.y);
	Matrix4x4 rotXMat = Matrix4x4::GetRotX(transform.rot.x);
	Matrix4x4 transMat = Matrix4x4::GetTranslate(GetCameraTargetPos());

	// 求めた位置を代入して計算
	Matrix4x4 mat = rotXMat * rotYMat * transMat;
	transform.pos = mat * rootVec;

	// オフセットを設定
	Vector3 offset = kPosOffset;
	// エイムしていたら専用のオフセットを足す
	if (GetPlayer()->IsAim())
	{
		offset += kAimPosOffset;
	}

	// Y位置オフセットを適用
	Vector3 targetPos = GetCameraTargetPos();
	targetPos.y += offset.y;
	SetCameraTargetPos(targetPos);
	transform.pos.y += offset.y;

	// X位置オフセットを適用
	Vector3 rightVec = Vector3::Up().Cross(GetCameraTargetPos() - transform.pos).Normalized();
	targetPos = GetCameraTargetPos();
	targetPos += rightVec * offset.x;
	SetCameraTargetPos(targetPos);
	transform.pos += rightVec * offset.x;
}

void CameraStateFree::Exit()
{
}

void CameraStateFree::Control()
{
	Transform& transform = m_owner.GetTransform();
	Vector2 stick = PadInput::GetInstance().GetStickInput(PadInput::LR::Right);

	// オプションの設定を反映
	auto& settings = Settings::GetInstance();
	const auto& data = settings.GetData();
	if (data.isInvertCameraX) stick.x *= -1.0f;
	if (data.isInvertCameraY) stick.y *= -1.0f;

	m_sensitivity = kSensitivity * settings.GetSensitivityRate();
	if (GetPlayer()->IsAim())
	{
		m_sensitivity = kAimSensitivity * settings.GetAimSensitivityRate();
	}
	if (data.isAimAssist)
	{
		AimFriction();
		AimMagnetism();
	}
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
