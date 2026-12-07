#include "Camera.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include "Utility/Matrix4x4.h"
#include <algorithm>
#include "Components/Transform.h"
#include "Components/State/StateMachine.h"
#include "State/CameraStateFree.h"
#include "System/ServiceLocator.h"
#include "Game/CollisionManager.h"
#include "EffekseerForDXLib.h"

namespace
{
	constexpr float kDefaultDist = 250.0f;
	const Vector3 kPosOffset = Vector3(70.0f, 170.0f,0.0f);
	const Vector3 kAimPosOffset = Vector3(0.0f, 0.0f, 0.0f);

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

	// ターゲット位置を計算
	m_cameraTargetPos = m_pPlayer.lock()->GetComponent<Transform>()->pos;

	// ベクトルを回転させて位置を求める
	Vector3 rootVec = Vector3(0, 0, -kDefaultDist);

	Matrix4x4 rotYMat = Matrix4x4::GetRotY(transform.rot.y);
	Matrix4x4 rotXMat = Matrix4x4::GetRotX(transform.rot.x);
	Matrix4x4 transMat = Matrix4x4::GetTranslate(m_cameraTargetPos);

	// 求めた位置を代入して計算
	Matrix4x4 mat = rotXMat * rotYMat * transMat;
	transform.pos = mat * rootVec;

	// オフセットを設定
	Vector3 offset = kPosOffset;
	// エイムしていたら専用のオフセットを足す
	if (m_pPlayer.lock()->IsAim())
	{
		offset += kAimPosOffset;
	}

	// Y位置オフセットを適用
	m_cameraTargetPos.y += offset.y;
	transform.pos.y += offset.y;

	// X位置オフセットを適用
	Vector3 rightVec = Vector3::Up().Cross(m_cameraTargetPos - transform.pos).Normalized();
	m_cameraTargetPos += rightVec * offset.x;
	transform.pos += rightVec * offset.x;

	// カメラと地形の当たり判定
	// 敵などのカプセルには反応させず、地形(ポリゴン)とだけ判定する
	auto result = ServiceLocator::GetInstance().GetCollisionManager().RayCast(m_cameraTargetPos, transform.pos, true);
	if (result.isHit)
	{
		Vector3 toCamera = result.hitPos - m_cameraTargetPos;
		float dist = toCamera.Length();
		// 壁から少し手前に置く(注視点を通り越さないように最低距離を残す)
		float newDist = (std::max)(dist - kWallMargin, 1.0f);
		transform.pos = m_cameraTargetPos + toCamera.Normalized() * newDist;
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

void Camera::AddRecoil(const Vector2& recoil)
{
	m_recoil += recoil;
}

