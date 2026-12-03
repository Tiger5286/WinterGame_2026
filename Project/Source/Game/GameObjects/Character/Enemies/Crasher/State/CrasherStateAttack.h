#pragma once
#include "CrasherState.h"

class SimpleAnimator;
class Attack;

// 攻撃するステート
class CrasherStateAttack :
    public CrasherState
{
public:
    CrasherStateAttack(Crasher& crasher);
    ~CrasherStateAttack();

    void Enter() override;
    void Update() override;
    void Exit() override;
    void Draw() override;

    ID GetID() const override { return ID::Attack; }

private:
	SimpleAnimator* m_pAnimator = nullptr;
    float m_frameCount = 0.0f;
    float m_prevFrameCount = 0.0f;
    std::shared_ptr<Attack> m_pAtk = nullptr;
};
