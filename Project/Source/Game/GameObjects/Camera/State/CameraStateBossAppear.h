#pragma once
#include "CameraState.h"

// ボス登場演出用のステート
class CameraStateBossAppear :
    public CameraState
{
public:
    CameraStateBossAppear(Camera& camera, const Vector3& pos, const Vector3& target);
    ~CameraStateBossAppear();

    void Enter() override;
    void Update() override;
    void Exit() override;

    ID GetID() const override { return ID::BossAppear; }

private:
    float m_frame = 0.0f;
    float m_prevFrame = 0.0f;
};
