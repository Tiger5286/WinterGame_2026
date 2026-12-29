#pragma once
#include "UIBase.h"
#include "Utility/Vector3.h"

/// <summary>
/// 敵に与えたダメージの数値を1つ表示するUI。浮かび上がりながら消える
/// </summary>
class DamageNumberUI :
    public UIBase
{
public:
    // ダメージの種類(色と大きさが変わる)
    enum class Type
    {
        NotHacked,  // ハッキングしていない敵への射撃
        Normal,     // ハッキング済みの敵への射撃
        WeakPoint,  // 弱点への射撃
        Hack,       // ハッキング
        Critical,   // クリティカルノードが発動したハッキング
    };

public:
    DamageNumberUI(int damage, const Vector3& worldPos, Type type);
    ~DamageNumberUI();

    void Init() override;
    void Update() override;
    void Draw() override;

    // 表示時間が終わったらtrue
    bool IsEnd() const override;

private:
    int m_damage = 0;
    // 数字を出すワールド座標
    Vector3 m_worldPos;
    Type m_type = Type::Normal;
    // 数字同士が重ならないように横にずらす量(ピクセル)
    int m_offsetX = 0;
    // 表示してからの経過フレーム
    int m_frame = 0;
};
