#pragma once
#include "Game/GameObjects/GameObject.h"
#include <memory>
#include <string>
#include <vector>

class Model;

/// <summary>
/// ステージセレクト画面の背景に、選択中のステージモデルを描画するクラス
/// ステージが変わったときは、暗転している間にモデルを入れ替える
/// </summary>
class StageSelectBackground :
    public GameObject
{
public:
    // ステージモデルのロードと解放はシーンが行うので、登録名だけを受け取る
    StageSelectBackground(const std::vector<std::wstring>& modelKeys);
    ~StageSelectBackground();

    void Init() override;
    void Update() override;
    void Draw() override;

    // 次に表示するステージを指定する(暗転してから切り替わる)
    void SetNextIndex(int index) { m_nextIndex = index; }

    // 今表示しているステージの番号(完全に暗くなった瞬間に変わる)
    int GetShowIndex() const { return m_showIndex; }

private:
    std::vector<std::wstring> m_modelKeys;
    std::vector<std::unique_ptr<Model>> m_pModels;

    int m_showIndex = 0;
    int m_nextIndex = 0;

    float m_blackRate = 1.0f;   // 暗転の割合(1.0で真っ暗)
};
