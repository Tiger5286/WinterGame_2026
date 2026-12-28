#include "CameraState.h"
#include "../Camera.h"

CameraState::CameraState(Camera& camera) :
	State(camera)
{
}

CameraState::~CameraState()
{
}

std::shared_ptr<Player> CameraState::GetPlayer() const
{
	return m_owner.m_pPlayer.lock();
}

const std::optional<Vector3>& CameraState::GetTargetObjectPos() const
{
	return m_owner.m_targetObjectPos;
}

float CameraState::GetFov() const
{
	return m_owner.m_fov;
}

void CameraState::SetFov(float fov)
{
	m_owner.m_fov = fov;
}

Vector3 CameraState::GetCameraTargetPos() const
{
	return m_owner.m_cameraTargetPos;
}

void CameraState::SetCameraTargetPos(const Vector3& pos)
{
	m_owner.m_cameraTargetPos = pos;
}

Vector3 CameraState::GetBossAppearPos() const
{
	return m_owner.m_bossAppearPos;
}

Vector3 CameraState::GetBossAppearTarget() const
{
	return m_owner.m_bossAppearTarget;
}
Vector2& CameraState::GetRecoil()
{
	return m_owner.m_recoil;
}

void CameraState::SetIsHitStage(bool isHitStage)
{
	m_owner.m_isHitStage = isHitStage;
}
