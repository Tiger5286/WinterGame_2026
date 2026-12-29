#pragma once
#include "SceneBase.h"
#include <memory>
#include "Game/ResultData.h"
#include "System/Menu.h"

class ResultUI;

class SceneResult :
    public SceneBase
{
public:
    SceneResult(SceneManager& sceneManager, const ResultData& data);
    ~SceneResult();

    void Load() override;
    void Init() override;
    void Update() override;
    void Draw() override;

private:
    void DrawBackground() const;

private:
    const ResultData m_data;

    std::unique_ptr<ResultUI> m_pUI;
    Menu m_menu;

    bool m_hasBackground = false;   // 背景画像をロードしたか
};

