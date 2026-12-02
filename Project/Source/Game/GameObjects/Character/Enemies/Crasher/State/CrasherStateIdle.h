#pragma once
#include "CrasherState.h"

// 何もしないステート
class CrasherStateIdle :
    public CrasherState
{
public:
    CrasherStateIdle(Crasher& crasher);
    ~CrasherStateIdle();

    void Enter() override;
    void Update() override;
    void Exit() override;

    ID GetID() const override { return ID::Idle; }
};
