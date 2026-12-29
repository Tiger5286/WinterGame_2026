#pragma once
#include "SceneBase.h"
#include <memory>
#include <string>
#include <vector>

class GameObjectManager;
class CollisionManager;
class HackingManager;
class Camera;
class Player;

class SceneMain :
    public SceneBase
{
public:
    SceneMain(SceneManager& sceneManager,int stage = 1);
    virtual ~SceneMain() override;

    void Load() override;
    std::wstring GetLoadBackgroundPath() const override;
    // 指定したステージの、ロード画面の背景画像のパスを作る
    static std::wstring MakeLoadBackgroundPath(int stage);

    void Init() override;
    void Update() override;
    void Draw() override;

protected:
    // ステージのフォルダを直接指定する(番号のないチュートリアルで使う)
    SceneMain(SceneManager& sceneManager, const std::wstring& stageFolderPath);

    // クリアしたときに呼ばれる
    virtual void OnClear();
    // プレイヤーが死んだときに呼ばれる(シーンが切り替わるまで毎フレーム呼ばれる)
    virtual void OnPlayerDead();
    // 敵が特殊ノードを落とすかどうか
    virtual bool CanDropSpecialNode() const { return true; }

    const std::shared_ptr<Player>& GetPlayer() const { return m_pPlayer; }
    const std::shared_ptr<Camera>& GetCamera() const { return m_pCamera; }

private:
	// プレイの結果を渡して、リザルト画面に切り替える
	void GoToResult(bool isClear);

    void InitGeneral();

private:
    std::unique_ptr<CollisionManager> m_pCollisionManager;
    std::shared_ptr<GameObjectManager> m_pGameObjectManager = nullptr;
    std::shared_ptr<HackingManager> m_pHackingManager = nullptr;

    std::shared_ptr<Player> m_pPlayer = nullptr;
    std::shared_ptr<Camera> m_pCamera = nullptr;

    const int m_nowStage;   // ステージの番号(チュートリアルは0)
    const std::wstring m_stageFolderPath;

    // リザルト画面に出す記録
    int m_playFrame = 0;    // プレイ時間(ポーズ中は進まない)
    int m_defeatNum = 0;    // 倒した敵の数

    std::vector<std::vector<std::wstring>> m_generalData;
};

