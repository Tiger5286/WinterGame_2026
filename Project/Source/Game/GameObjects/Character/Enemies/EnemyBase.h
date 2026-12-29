#pragma once
#include "../Character.h"
#include "Components/Hackable.h"
#include "Game/SpawnContext.h"
#include "Game/UI/DamageNumberUI.h"

class Player;
class GameObjectManager;

class EnemyBase :
    public Character
{
public:
    EnemyBase(const SpawnContext::Info& info);
    virtual ~EnemyBase() override;

    virtual void Init() override = 0;
    virtual void Update() override = 0;
    virtual void Draw() override = 0;

    /// <summary>
    /// ダメージを受け、ダメージの数値を画面に出す
    /// </summary>
    /// <param name="damage">ダメージ量</param>
    /// <param name="hitPos">数値を出すワールド座標</param>
    /// <param name="type">ダメージの種類(数値の見た目が変わる)</param>
    void OnDamage(int damage, const Vector3& hitPos, DamageNumberUI::Type type);
    virtual bool IsDying() = 0;
protected:
    virtual void Death() = 0;
    virtual void OnHacked(Hackable::HackedData data);
    void OnWasShot(const CollisionManager::ShotInfo& info) override;
    void DropSpecialNode();

protected:
    std::weak_ptr<Player> m_pPlayer;
    std::weak_ptr<GameObjectManager> m_pGameObjectManager;
    const bool m_canDropSpecialNode;    // 倒されたときに特殊ノードを落とすかどうか
};