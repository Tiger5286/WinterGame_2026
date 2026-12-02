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
#ifdef _DEBUG
    void Draw() override;
#endif

    ID GetID() const override { return ID::Move; }
};
