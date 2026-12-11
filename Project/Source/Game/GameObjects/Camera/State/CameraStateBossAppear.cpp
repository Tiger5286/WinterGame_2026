#include "CameraStateBossAppear.h"
#include "../Camera.h"
#include "Utility/MyLib.h"
#include "Components/Transform.h"

namespace
{
	constexpr int kChangePosFrame = 31;	// 位置を変えるフレーム数
}

CameraStateBossAppear::CameraStateBossAppear(Camera& camera, const Vector3& pos, const Vector3& target) :
	CameraState(camera)
{
}

CameraStateBossAppear::~CameraStateBossAppear()
{
}

void CameraStateBossAppear::Enter()
{
	// エイム中のFOVが引き継がれないように通常の視野角に戻す
	SetFov(Camera::kDefaultFov);
}

void CameraStateBossAppear::Update()
{
	m_prevFrame = m_frame;
	m_frame += m_owner.GetTimeScale();

	if (MyLib::CheckFrameTriggered(m_frame, m_prevFrame, kChangePosFrame))
	{
		m_owner.GetTransform().pos = GetBossAppearPos();
		SetCameraTargetPos(GetBossAppearTarget());
	}
}

void CameraStateBossAppear::Exit()
{
}
