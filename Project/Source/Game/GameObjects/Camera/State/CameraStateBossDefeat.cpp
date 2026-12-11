#include "CameraStateBossDefeat.h"
#include "../Camera.h"
#include "Components/Transform.h"
#include "System/Time.h"
#include "Utility/Matrix4x4.h"

namespace
{
	const Vector3 kPosOffset[3] = {
		{ 1.0f, 1.0f, -1.0 },
		{ -1.0f, -1.0f, -1.0f },
		{ 0.0f, 0.0f, -1.0f }
	};

	constexpr float kPosOffsetScale = 400.0f;

	constexpr int kCameraChangeFrame[] = { 1, 60, 120 };

	constexpr int kEndFrame = 180;
}

CameraStateBossDefeat::CameraStateBossDefeat(Camera& camera, const Vector3& pos, float rotY) :
	CameraState(camera),
	m_bossPos(pos),
	m_rotY(rotY)
{
}

CameraStateBossDefeat::~CameraStateBossDefeat()
{
}

void CameraStateBossDefeat::Enter()
{
	Time::GetInstance().SetTimeScale(0.0f);
	// エイム中のFOVが引き継がれないように通常の視野角に戻す
	SetFov(Camera::kDefaultFov);
}

void CameraStateBossDefeat::Update()
{
	// タイムスケール関係なく経過フレームをカウントする
	m_frame++;

	for (int i = 0; i < 3; i++)
	{
		if (m_frame == kCameraChangeFrame[i])
		{
			Vector3 pos = m_bossPos + (kPosOffset[i] * kPosOffsetScale) * Matrix4x4::GetRotY(m_rotY);
			m_owner.GetTransform().pos = pos;
			SetCameraTargetPos(m_bossPos);
		}
	}

	if (m_frame >= kEndFrame)
	{
		Time::GetInstance().SetTimeScale(1.0f);
	}
}

void CameraStateBossDefeat::Exit()
{
}
