#pragma once
#include "DxLib.h"
#include "../EnemyBase.h"
#include "Components/Hackable.h"
#include "Game/SpawnContext.h"

class Model;
class EnemyHPUI;
class HitboxSphere;

class Crasher :
    public EnemyBase
{
public:
    static constexpr int kMaxHp = 1000;  // 仮の値

public:
    Crasher(const SpawnContext::Info& info);
    ~Crasher();

    void Init() override;
    void Update() override;
    void Draw() override;

    // 死亡ステート中かどうか
    bool IsDying() override;

private:
    void Death() override;
    void OnHacked(Hackable::HackedData data) override;

    void SetHitbox();

private:
    std::unique_ptr<Model> m_pModel;
    std::shared_ptr<EnemyHPUI> m_pHPUI = nullptr;

    HitboxSphere* m_weakPoint = nullptr;

    // 弱点ハッチ開閉用
    int m_frame = 0;
    int m_hatchFrame = -1;
    MATRIX m_defaultHatchMatrix = {};
    float m_nowHatchAngle = 0.0f;
    float m_targetHatchAngle = 0.0f;

    friend class CrasherState;
};
