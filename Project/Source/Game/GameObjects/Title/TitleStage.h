#pragma once
#include "Game/GameObjects/GameObject.h"
#include <memory>
#include <string>

class Model;

/// <summary>
/// タイトル画面の背景に置くステージ(見た目だけで当たり判定はない)
/// </summary>
class TitleStage :
    public GameObject
{
public:
    // ステージモデルのロードと解放はシーンが行うので、登録名だけを受け取る
    TitleStage(const std::wstring& modelKey);
    ~TitleStage();

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    std::wstring m_modelKey;
    std::unique_ptr<Model> m_pModel;
};
