#pragma once
#include "CameraState.h"

// ボス撃破演出用のステート
class CameraStateBossDefeat :
    public CameraState
{
public:
    CameraStateBossDefeat(Camera& camera, const Vector3& pos, float rotY);
    ~CameraStateBossDefeat();

    void Enter() override;
    void Update() override;
    void Exit() override;

    ID GetID() const override { return ID::BossDefeat; }

private:
	int m_frame = 0;    // 経過フレーム数(タイムスケールに関連付けないためint)
	Vector3 m_bossPos;    // 撃破したボスの位置
    float m_rotY;
};
