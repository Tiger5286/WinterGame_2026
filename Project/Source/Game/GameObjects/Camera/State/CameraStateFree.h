#pragma once
#include "CameraState.h"

// プレイヤーの周りを自由に回せるステート
class CameraStateFree :
    public CameraState
{
public:
    CameraStateFree(Camera& camera);
    ~CameraStateFree();

    void Enter() override;
    void Update() override;
    void Exit() override;

    ID GetID() const override { return ID::Free; }

private:
    void Control();
    void AimFriction();     // エイムアシスト(感度を下げる)
    void AimMagnetism();    // エイムアシスト(吸いつき)
    void ApplyRecoil();
    void UpdateFov();

private:
    float m_sensitivity = 0.0f;
};
