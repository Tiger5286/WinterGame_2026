#pragma once
#include "Game/GameObjects/GameObject.h"
#include <memory>

class Model;
class SimpleAnimator;

/// <summary>
/// タイトル画面でプレイヤーの横に浮いているミニドローン
/// </summary>
class TitleDrone :
    public GameObject
{
public:
    TitleDrone();
    ~TitleDrone();

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    // 現在のフレームに合わせて上下に揺らした位置をモデルに反映する
    void UpdatePos();

private:
    std::unique_ptr<Model> m_pModel;
    SimpleAnimator* m_animator = nullptr;
    int m_swingFrame = 0;   // 揺れの経過フレーム
};
