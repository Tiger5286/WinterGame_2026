#pragma once
#include "Game/GameObjects/GameObject.h"
#include <memory>

class Model;
class SimpleAnimator;

/// <summary>
/// ロード画面の中央で回っているミニドローン
/// </summary>
class LoadDrone :
    public GameObject
{
public:
    LoadDrone();
    ~LoadDrone();

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    // 現在のフレームに合わせて回転させ、上下に揺らした位置をモデルに反映する
    void UpdateTransform();

private:
    std::unique_ptr<Model> m_pModel;
    SimpleAnimator* m_animator = nullptr;
    int m_swingFrame = 0;   // 揺れの経過フレーム
    int m_rotFrame = 0;     // 回転の経過フレーム
};
