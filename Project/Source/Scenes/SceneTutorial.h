#pragma once
#include "SceneMain.h"
#include <memory>

class TutorialManager;

/// <summary>
/// チュートリアル専用のシーン。
/// ステージの生成や更新はSceneMainと同じで、手順の進行と、クリア時と死亡時の処理を足している。
/// </summary>
class SceneTutorial :
    public SceneMain
{
public:
    SceneTutorial(SceneManager& sceneManager);
    ~SceneTutorial() override;

    void Load() override;
    void Init() override;
    void Update() override;

private:
    // リザルト画面を出さずにステージセレクトに戻る
    void OnClear() override;
    // リザルト画面を出さずにやり直す
    void OnPlayerDead() override;

private:
    std::unique_ptr<TutorialManager> m_pTutorialManager;
    bool m_isInitialized = false;   // ロード中に更新されないようにするためのフラグ
};
