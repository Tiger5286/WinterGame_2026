#pragma once
#include "Game/ResultData.h"

/// <summary>
/// リザルト画面の見出しと戦績を、順番に表示するクラス
/// SceneResultだけが使うので、UIManagerには登録せずシーンが直接持つ
/// </summary>
class ResultUI
{
public:
    ResultUI(const ResultData& data);

    void Update();
    void Draw() const;

    // 表示演出を飛ばして、すべて表示する
    void Skip();

    // すべて表示し終わったらtrue
    bool IsFinished() const;

private:
    void DrawHeader() const;
    void DrawRecords() const;

private:
    const ResultData m_data;
    int m_frame = 0;    // 表示演出の経過フレーム
};
