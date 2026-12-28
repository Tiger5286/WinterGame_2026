#include "Camera.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include "Utility/Matrix4x4.h"
#include <algorithm>
#include "Components/Transform.h"
#include "Components/State/StateMachine.h"
#include "State/CameraStateFree.h"
#include "State/CameraStateBossAppear.h"
#include "State/CameraStateBossDefeat.h"
#include "State/CameraStateLookAround.h"
#include "System/ServiceLocator.h"
#include "Game/CollisionManager.h"
#include "EffekseerForDXLib.h"
#include "System/EventManager.h"

namespace
{
	constexpr float kRotXLimit = DX_PI_F / 2 - 0.01f;

	// 地形に当たったとき、壁からどれだけ手前にカメラを置くか
	constexpr float kWallMargin = 30.0f;

	constexpr float kNear = 20.0f;
	constexpr float kFar = 5000.0f;
}

Camera::Camera()
{
	AddComponent<StateMachine<Camera>>(*this);
}

void Camera::Init()
{
	Transform& transform = *GetComponent<Transform>();
	transform.pos = Vector3(0, 0, 0);
	SetCameraPositionAndTarget_UpVecY(transform.pos, m_cameraTargetPos);
	SetupCamera_Perspective(kDefaultFov);
	SetCameraNearFar(kNear, kFar);

	auto stateMachine = GetComponent<StateMachine<Camera>>();
	stateMachine->ChangeState(std::make_unique<CameraStateFree>(*this));

	auto& eventManager = EventManager::GetInstance();

	eventManager.Register(L"BossAreaEnter", [this]() {
		GetComponent<StateMachine<Camera>>()->ChangeState(std::make_unique<CameraStateBossAppear>(*this,m_bossAppearPos,m_bossAppearTarget));
		}, shared_from_this());

	eventManager.Register(L"BossAppearEnd", [this]() {
		GetComponent<StateMachine<Camera>>()->ChangeState(std::make_unique<CameraStateFree>(*this));
		}, shared_from_this());

	eventManager.Register(L"BossDeath", [this]() {
		GetComponent<StateMachine<Camera>>()->ChangeState(std::make_unique<CameraStateBossDefeat>(*this, m_bossDefeatPos, m_bossDefeatRotY));
		}, shared_from_this());
}

void Camera::Update()
{
	Transform& transform = *GetComponent<Transform>();

	// ステートごとの処理(向きや視野角の更新)
	GetComponent<StateMachine<Camera>>()->Update();

	// X軸回転の上限下限を設定(真上・真下を越えないように)
	transform.rot.x = std::clamp(transform.rot.x, -kRotXLimit, kRotXLimit);
	// Y軸回転が一定以上回ったらラップする
	while (transform.rot.y > DX_PI_F * 2) transform.rot.y -= DX_PI_F * 2;
	while (transform.rot.y < 0.0f) transform.rot.y += DX_PI_F * 2;

	// カメラと地形の当たり判定
	// 敵などのカプセルには反応させず、地形(ポリゴン)とだけ判定する
	if (m_isHitStage)
	{
		auto result = ServiceLocator::GetInstance().GetCollisionManager().RayCast(m_cameraTargetPos, transform.pos, true);
		if (result.isHit)
		{
			Vector3 toCamera = result.hitPos - m_cameraTargetPos;
			float dist = toCamera.Length();
			// 壁から少し手前に置く(注視点を通り越さないように最低距離を残す)
			float newDist = (std::max)(dist - kWallMargin, 1.0f);
			transform.pos = m_cameraTargetPos + toCamera.Normalized() * newDist;
		}
	}

	// ライトの方向をカメラの向きに合わせる
	Vector3 lightDir = (m_cameraTargetPos - transform.pos).Normalized();
	// y軸の方向を調整する
	lightDir.y = -0.5f;
	SetLightDirection(lightDir);

	// 視野角を適用(値はステートで決める)
	SetupCamera_Perspective(m_fov);

	// DxLibのカメラに適用
	SetCameraPositionAndTarget_UpVecY(transform.pos, m_cameraTargetPos);

	// Effekseerと同期
	Effekseer_Sync3DSetting();
}

void Camera::Draw()
{
	// 処理なし
}

void Camera::StartLookAround(const Vector3& pos)
{
	GetComponent<StateMachine<Camera>>()->ChangeState(std::make_unique<CameraStateLookAround>(*this, pos));
}

void Camera::AddRecoil(const Vector2& recoil)
{
	m_recoil += recoil;
}

