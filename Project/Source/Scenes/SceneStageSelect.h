#pragma once
#include "SceneBase.h"
#include <memory>

class GameObjectManager;
class Camera;
class StageSelectBackground;
class StageSelectUI;

class SceneStageSelect :
    public SceneBase
{
public:
    SceneStageSelect(SceneManager& sceneManager);
    ~SceneStageSelect();

    void Load() override;

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    // 入力に応じてステージの選択とシーンの切り替えをする
    void UpdateInput();

    // 背景に表示しているステージに合わせてカメラの位置を変える
    void UpdateCameraStage();

private:
    std::unique_ptr<GameObjectManager> m_pGameObjectManager;
    std::shared_ptr<StageSelectBackground> m_pBackground;
    std::shared_ptr<Camera> m_pCamera;
    std::unique_ptr<StageSelectUI> m_pUI;

    int m_selectIndex = 0;
    int m_cameraIndex = 0;      // カメラが今映しているステージの番号
    bool m_isDecided = false;   // 次のシーンが決まったらtrue(フェード中の入力を無視する)
};
