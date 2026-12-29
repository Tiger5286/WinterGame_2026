#pragma once
#include "Components/State/State.h"
#include "Utility/Vector2.h"

class Player;

class PlayerState : public State<Player>
{
public:
	static constexpr float kJogAccel = 0.5f;
	static constexpr float kRunAccel = 1.0f;
	static constexpr float kAirAccel = 0.5f;

	static constexpr float kMaxJogSpeed = 5.0f;
	static constexpr float kMaxRunSpeed = 10.0f;

	static constexpr float kMaxHoverSpeed = 5.0f;
	static constexpr float kHoverAccel = 0.2f;

public:
	enum class ID
	{
		Idle,
		Move,
		Jump,
		Fall,
		Land,
		Hover,
		Dodge,
		Hit,
		Death,
		
		Num
	};

public:
	PlayerState(Player& player) :
		State(player)
	{
	}
	virtual ~PlayerState() = default;

	virtual void Enter() override abstract;
	virtual void Update() override abstract;
	virtual void Exit() override abstract;

	virtual ID GetID() const abstract;

	/// <summary>
	/// このステートで使用するアニメーションが上下別再生するかどうか
	/// </summary>
	/// <returns>true:上下別再生する / false:乗別再生しない</returns>
	virtual bool CanSplitBody() const { return true; }

protected:	// ステートが使っていいプレイヤーのメンバ
	float GetCameraAngleY() const;
	float GetAngle() const;
	float GetThruster() const;
	void SetAngle(float angle);

	bool IsRun() const;
	void SetIsRun(bool isRun);

	bool IsAim() const;

	// 操作入力(プレイヤーが操作できないときは入力なしとして扱う)
	Vector2 GetMoveInput() const;
	bool IsPressedButton(int xInput) const;
	bool IsTriggeredButton(int xInput) const;
	bool IsTriggeredJump() const;
	bool IsTriggeredDash() const;

	// State共通で使う処理
	void UpdateMove(float accel, float maxSpeed);

	void Die();

	void UseThruster(float usedThruster);
	bool ChangeStateDodge();
	bool ChangeStateHover();
};

