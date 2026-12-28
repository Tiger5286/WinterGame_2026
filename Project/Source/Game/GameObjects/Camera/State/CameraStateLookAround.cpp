#include "CameraStateLookAround.h"
#include "../Camera.h"
#include "Components/Transform.h"
#include "Game.h"
#include <cmath>

namespace
{
	// 1周するのにかかるフレーム数
	constexpr int kCycleFrame = Game::kFPS * 40;
	constexpr float kRotSpeed = DX_TWO_PI_F / kCycleFrame;

	// 少しだけ見下ろす
	constexpr float kLookDownAngle = DX_PI_F / 180.0f * 8.0f;
}

CameraStateLookAround::CameraStateLookAround(Camera& camera, const Vector3& pos) :
	CameraState(camera),
	m_pos(pos)
{
}

CameraStateLookAround::~CameraStateLookAround()
{
}

void CameraStateLookAround::Enter()
{
	SetFov(Camera::kDefaultFov);
	// 動かない位置から見回すだけなので、地形との当たり判定はしない
	SetIsHitStage(false);

	Transform& transform = m_owner.GetTransform();
	transform.pos = m_pos;
	transform.rot = Vector3::Zero();
	UpdateTargetPos();
}

void CameraStateLookAround::Update()
{
	// 一定の速さで見回すため、タイムスケールは使わない
	m_owner.GetTransform().rot.y += kRotSpeed;
	UpdateTargetPos();
}

void CameraStateLookAround::Exit()
{
	SetIsHitStage(true);
}

void CameraStateLookAround::UpdateTargetPos()
{
	const float rotY = m_owner.GetTransform().rot.y;
	Vector3 dir;
	dir.x = std::sin(rotY) * std::cos(kLookDownAngle);
	dir.y = -std::sin(kLookDownAngle);
	dir.z = std::cos(rotY) * std::cos(kLookDownAngle);
	SetCameraTargetPos(m_pos + dir);
}
