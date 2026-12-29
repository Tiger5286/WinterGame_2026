#pragma once
#include "SceneMain.h"

/// <summary>
/// チュートリアル専用のシーン。
/// ステージの生成や更新はSceneMainと同じで、クリア時と死亡時の処理だけが違う。
/// </summary>
class SceneTutorial :
    public SceneMain
{
public:
    SceneTutorial(SceneManager& sceneManager);
    ~SceneTutorial() override;

private:
    // リザルト画面を出さずにステージセレクトに戻る
    void OnClear() override;
    // リザルト画面を出さずにやり直す
    void OnPlayerDead() override;
};
