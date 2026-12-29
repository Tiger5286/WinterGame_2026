#pragma once
#include "UIBase.h"
#include <string>

/// <summary>
/// チュートリアルの説明文とボタンを画面の上に表示するUI
/// </summary>
class TutorialUI :
    public UIBase
{
public:
    TutorialUI();
    ~TutorialUI() override;

    void Init() override;
    void Update() override;
    void Draw() override;

    /// <summary>
    /// 表示する説明を切り替える
    /// </summary>
    /// <param name="button">ボタンの名前(LStick, RStick, LStickPush, A, AHold, RB, LTHold, RTHold, ABXY, Alert)</param>
    /// <param name="text">説明文</param>
    /// <param name="subText">補足の説明文(空なら表示しない)</param>
    void SetStep(const std::wstring& button, const std::wstring& text, const std::wstring& subText);

    // 達成度を0～1で設定する。1になると達成の表示になる
    void SetRate(float rate) { m_rate = rate; }

    // 説明を消して、画面の中央に「チュートリアル完了」を表示する
    void SetComplete();

private:
    void DrawStep() const;
    void DrawComplete() const;
    void DrawButton(int centerX, int centerY) const;

private:
    std::wstring m_button;
    std::wstring m_text;
    std::wstring m_subText;
    float m_rate = 0.0f;
    bool m_isComplete = false;
    int m_frame = 0;    // 説明が切り替わってから経ったフレーム数(演出用)
};
