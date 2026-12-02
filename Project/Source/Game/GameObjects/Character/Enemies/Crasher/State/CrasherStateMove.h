#pragma once
#include "CrasherState.h"

// 移動するステート
class CrasherStateMove :
    public CrasherState
{
public:
    CrasherStateMove(Crasher& crasher);
    ~CrasherStateMove();

    void Enter() override;
    void Update() override;
    void Exit() override;

    ID GetID() const override { return ID::Move; }
};
