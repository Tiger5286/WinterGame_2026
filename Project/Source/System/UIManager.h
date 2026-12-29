#pragma once
#include <list>
#include <memory>

class UIBase;

class UIManager
{
public:
	static UIManager& GetInstance();
	~UIManager() = default;

	UIManager(const UIManager&) = delete;
	UIManager& operator=(const UIManager&) = delete;
private:
	UIManager() = default;
public:

	void Init();
	void Update();
	void Draw();

	/// <summary>
	/// UIを追加する
	/// </summary>
	/// <param name="ui">追加するUIのポインタ</param>
	void AddUI(const std::shared_ptr<UIBase>& ui);

	/// <summary>
	/// 一時的なUIを追加する。UIManagerが所有し、IsEnd()がtrueになったら消す
	/// </summary>
	/// <param name="ui">追加するUIのポインタ</param>
	void AddTemporaryUI(const std::shared_ptr<UIBase>& ui);

private:
	std::list<std::weak_ptr<UIBase>> m_uiList;
	// 一時的なUIの所有権を持つリスト(更新と描画はm_uiListで行う)
	std::list<std::shared_ptr<UIBase>> m_temporaryUIs;
	int m_minLayer = 0;
	int m_maxLayer = 0;
};

