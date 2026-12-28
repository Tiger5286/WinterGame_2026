#pragma once
#include "CameraState.h"

// 同じ位置から周りをゆっくり見回すステート
class CameraStateLookAround :
    public CameraState
{
public:
    CameraStateLookAround(Camera& camera, const Vector3& pos);
    ~CameraStateLookAround();

    void Enter() override;
    void Update() override;
    void Exit() override;

    ID GetID() const override { return ID::LookAround; }

private:
    // カメラの向きに合わせて注視点を決める
    void UpdateTargetPos();

private:
    Vector3 m_pos;  // カメラを置く位置
};
