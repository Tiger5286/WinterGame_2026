#pragma once
#include "DxLib.h"
#include "Utility/Vector2.h"

class PadInput
{
public:
	static PadInput& GetInstance();
	virtual ~PadInput() = default;

	enum class LR
	{
		Left,
		Right
	};

	enum DPad
	{
		Left,
		Right,
		Up,
		Down
	};

	enum class Direction8
	{
		None = -1,
		Right,
		UpRight,
		Up,
		UpLeft,
		Left,
		DownLeft,
		Down,
		DownRight
	};

private:
	PadInput(const PadInput&) = delete;
	PadInput& operator=(const PadInput&) = delete;
	PadInput() = default;
public:

	void Update();

	/// <summary>
	/// 入力の有効・無効を切り替える
	/// 無効の間はすべての入力が「押されていない」扱いになる(実際の入力は記録し続ける)
	/// </summary>
	void SetEnable(bool isEnable) { m_isEnable = isEnable; }

	bool IsPressed(int xInput);
	bool IsTriggerd(int xInput, bool isMargeStickAndDPad = false);
	bool IsReleased(int xInput);

	Vector2 GetStickInput(LR lr);
	Direction8 GetStickDirection8(LR lr);

	bool IsPressedTrigger(LR lr);
	bool IsTriggeredTrigger(LR lr);
	bool IsReleasedTrigger(LR lr);

private:
	// 有効・無効に関係なく、実際のスティックの入力を返す
	Vector2 GetRawStickInput(LR lr) const;
	Vector2 ConvertStickInput(const Vector2& stick) const;
	bool IsPrevPressedTrigger(LR lr);

private:
	XINPUT_STATE m_nowInput = {};
	XINPUT_STATE m_prevInput = {};

	bool m_isEnable = true;	// falseの間は入力を受け付けない
};

