#pragma once
#include "SceneBase.h"
#include "System/Menu.h"
#include <string>

class SceneOption :
    public SceneBase
{
public:
    SceneOption(SceneManager& sceneManager);
    ~SceneOption();

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    // オンオフを切り替える項目を作る
    Menu::ItemInfo MakeSwitchItem(const std::wstring& name, bool& value);
    // 感度を段階で変える項目を作る(barRateはバーの表示に使う)
    Menu::ItemInfo MakeSensitivityItem(const std::wstring& name, int& level, float& barRate);

    // 切り替えの入力があればvalueを反転し、反転したらtrueを返す
    bool UpdateSwitch(bool& value) const;

private:
    Menu m_menu;

    // 感度のバーの割合(0.0～1.0)
    float m_sensitivityBarRate = 0.0f;
    float m_aimSensitivityBarRate = 0.0f;
};
