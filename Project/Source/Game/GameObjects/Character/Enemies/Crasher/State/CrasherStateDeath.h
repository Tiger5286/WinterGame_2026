#pragma once
#include "CrasherState.h"

class CrasherStateDeath :
    public CrasherState
{
public:
    CrasherStateDeath(Crasher& crasher);
    ~CrasherStateDeath();

    void Enter() override;
    void Update() override;
    void Exit() override;

    ID GetID() const override { return ID::Death; }
};
