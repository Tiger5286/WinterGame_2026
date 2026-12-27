#pragma once
#include "SceneBase.h"
#include <memory>

class GameObjectManager;
class TitleUI;

class SceneTitle :
    public SceneBase
{
public:
    SceneTitle(SceneManager& sceneManager);
    ~SceneTitle();

    void Load() override;

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    // カメラとライトを設定する
    void InitCamera();

private:
    std::unique_ptr<GameObjectManager> m_pGameObjectManager;
    std::unique_ptr<TitleUI> m_pTitleUI;
};
