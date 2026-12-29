#pragma once

/// <summary>
/// ロード画面の文字とゲージを描画するクラス
/// SceneLoadだけが使うので、UIManagerには登録せずシーンが直接持つ
/// </summary>
class LoadUI
{
public:
    void Update();
    void Draw() const;

    /// <summary>
    /// ロードの進み具合を設定する。ゲージはこの値に向かって滑らかに伸びる
    /// </summary>
    /// <param name="rate">0:開始 / 1:完了</param>
    void SetLoadRate(float rate) { m_loadRate = rate; }

    // ゲージが最後まで埋まったらtrue
    bool IsFull() const { return m_showRate >= 1.0f; }

private:
    void DrawGauge() const;

private:
    float m_loadRate = 0.0f;    // 実際のロードの進み具合
    float m_showRate = 0.0f;    // ゲージに表示している進み具合
    int m_blinkFrame = 0;       // 点滅の経過フレーム
};
