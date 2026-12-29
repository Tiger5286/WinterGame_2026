#pragma once
#include <memory>
#include <string>

class SceneManager;

class SceneBase : public std::enable_shared_from_this<SceneBase>
{
public:
	SceneBase(SceneManager& sceneManager);
	virtual ~SceneBase() = default;

	/// <summary>
	/// ここではロード処理のみを書き、ロードしたリソースはInit以降で使用する
	/// </summary>
	virtual void Load() {}

	/// <summary>
	/// このシーンをロードしている間、ロード画面の背景に出す画像のパスを返す。空なら黒背景になる
	/// </summary>
	virtual std::wstring GetLoadBackgroundPath() const { return L""; }

	virtual void Init() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;

protected:
	void DrawGrid();

protected:
	SceneManager& m_sceneManager;
};

