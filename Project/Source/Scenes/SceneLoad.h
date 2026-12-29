#pragma once
#include "SceneBase.h"
#include <memory>

class LoadDrone;
class LoadUI;

class SceneLoad :
    public SceneBase
{
public:
    SceneLoad(SceneManager& sceneManager,std::shared_ptr<SceneBase> pNextScene);
    ~SceneLoad();

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    // ドローンを映すカメラとライトの設定をする
    void InitCamera();

    // フレームの余った時間を使ってロードを進める
    void AdvanceLoad() const;

    // ロードの進み具合を0～1で取得する
    float GetLoadRate() const;

    void DrawBackground() const;

private:
    std::shared_ptr<LoadDrone> m_pDrone;
    std::unique_ptr<LoadUI> m_pUI;

    int m_firstLoadNum = 0;

    // ロード画面が始まってからのフレームをカウントする
    int m_frame = 0;

    // 背景画像があるならtrue
    bool m_hasBackground = false;

    // ロード画面を終わるためのフェードアウトが始まったらtrue
    bool m_isEnd = false;

    // ロードが終わった後に始まるシーン
    std::shared_ptr<SceneBase> m_pNextScene;
};
