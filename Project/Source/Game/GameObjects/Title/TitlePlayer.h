#pragma once
#include "Game/GameObjects/GameObject.h"
#include <memory>

class Model;
class SimpleAnimator;

/// <summary>
/// タイトル画面で壁にもたれて座っているプレイヤー(操作はできない)
/// </summary>
class TitlePlayer :
    public GameObject
{
public:
    TitlePlayer();
    ~TitlePlayer();

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    std::unique_ptr<Model> m_pModel;
    SimpleAnimator* m_animator = nullptr;
};
