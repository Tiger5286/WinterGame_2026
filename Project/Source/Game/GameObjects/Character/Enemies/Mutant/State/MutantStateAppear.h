#pragma once
#include "MutantState.h"

// 登場時のステート
// 一定時間たったらプレイヤーの周りをまわる
class MutantStateAppear :
    public MutantState
{
public:
    MutantStateAppear(Mutant& mutant);
    ~MutantStateAppear();

    void Enter() override;
    void Update() override;
    void Exit() override;

    ID GetID() const override { return ID::Appear; }

private:
    float m_frame = 0.0f;	// 登場してからの経過時間
    float m_prevFrame = 0.0f;
};