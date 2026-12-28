#pragma once
#include <string>
#include <vector>

/// <summary>
/// ステージセレクト画面のUI(ステージ名、左右の矢印、操作案内)を描画するクラス
/// SceneStageSelectだけが使うので、UIManagerには登録せずシーンが直接持つ
/// </summary>
class StageSelectUI
{
public:
    StageSelectUI(const std::vector<std::wstring>& stageNames);

    void Update();
    void Draw() const;

    void SetSelectIndex(int index) { m_selectIndex = index; }

private:
    std::vector<std::wstring> m_stageNames;
    int m_selectIndex = 0;
    int m_swingFrame = 0;   // 矢印の揺れの経過フレーム
};
