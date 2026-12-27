#pragma once

/// <summary>
/// タイトル画面の文字(タイトルと入力案内)を描画するクラス
/// SceneTitleだけが使うので、UIManagerには登録せずシーンが直接持つ
/// </summary>
class TitleUI
{
public:
    void Update();
    void Draw() const;

private:
    int m_blinkFrame = 0;   // 点滅の経過フレーム
};
