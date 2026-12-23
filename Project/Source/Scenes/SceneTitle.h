#pragma once
#include "SceneBase.h"
#include <memory>

class Model;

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
    std::unique_ptr<Model> m_pStageModel;
    std::unique_ptr<Model> m_pPlayerModel;
    std::unique_ptr<Model> m_pDroneModel;
};

