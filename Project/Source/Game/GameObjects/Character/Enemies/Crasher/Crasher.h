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
    static constexpr int kMaxHp = 300;  // 仮の値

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
    // TODO : モデルがまだ無いのでnullptrのまま。モデルができたらInit()で読み込む
    std::unique_ptr<Model> m_pModel;
    std::shared_ptr<EnemyHPUI> m_pHPUI = nullptr;

    HitboxSphere* m_weakPoint = nullptr;

    friend class CrasherState;
};
