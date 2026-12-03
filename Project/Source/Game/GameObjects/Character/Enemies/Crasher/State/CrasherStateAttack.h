#pragma once
#include "CrasherState.h"

class SimpleAnimator;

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

    ID GetID() const override { return ID::Attack; }

private:
	SimpleAnimator* m_pAnimator = nullptr;
};
