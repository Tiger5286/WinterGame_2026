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
    /// <param name="startPart">どのパートから始めるか(死亡してやり直すときに使う)</param>
    SceneTutorial(SceneManager& sceneManager, int startPart = 1);
    ~SceneTutorial() override;

    void Load() override;
    void Init() override;
    void Update() override;

private:
    // リザルト画面を出さずに、完了の表示を始める(少し経ったらステージセレクトに戻る)
    void OnClear() override;
    // リザルト画面を出さずに、今のパートの最初からやり直す
    void OnPlayerDead() override;
    // 特殊ノードは教えないので落とさない
    bool CanDropSpecialNode() const override { return false; }

private:
    std::shared_ptr<TutorialManager> m_pTutorialManager;
    const int m_startPart;
    bool m_isCleared = false;
    int m_clearedFrame = 0;         // クリアしてから経ったフレーム数
    bool m_isInitialized = false;   // ロード中に更新されないようにするためのフラグ
};
