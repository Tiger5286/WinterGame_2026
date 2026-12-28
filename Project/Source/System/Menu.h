#pragma once
#include <string>
#include <functional>
#include <vector>
#include "Resource/Font.h"

class Menu
{
public:
	// 項目の幅の初期値(背景画像の幅と同じ)
	static constexpr int kDefaultWidth = 350;

	enum class Type
	{
		Normal,
		Bar,
		Switch
	};

	struct ItemInfo
	{
		std::wstring name;
		std::function<void()> action;
		Type type = Type::Normal;
		float* pBarRate = nullptr;
		bool* pSwitch = nullptr;
	};

private:
	struct Item
	{
		ItemInfo info;
		float scale = 0.0f;
		float colorRate = 0.0f;
	};

public:

	Menu();
	~Menu();

	/// <summary>
	/// メニューの初期化
	/// </summary>
	/// <param name="actions">メニューのアクションの配列</param>
	/// <param name="x">メニューの一番上の項目の真ん中座標X</param>
	/// <param name="y">メニューの真ん中座標Y</param>
	/// <param name="scale">メニュー全体の大きさの倍率</param>
	/// <param name="width">項目の幅</param>
	void Init(std::vector<ItemInfo> infos,int x,int y,float scale = 1.0f,int width = kDefaultWidth);
	void Update();
	void Draw();

private:
	// 項目の背景を描画する(幅が画像と違うときは、角が崩れないように中央だけを伸ばす)
	void DrawItemBack(int centerX, int centerY, float scale, int graphHandle) const;

private:
	std::vector<Item> m_items;	// メニューのアクション(関数)を格納する配列
	int m_selectIndex = 0;			// 選択中のメニューの番号

	int m_x = 0;
	int m_y = 0;
	float m_scale = 1.0f;
	int m_width = kDefaultWidth;
};