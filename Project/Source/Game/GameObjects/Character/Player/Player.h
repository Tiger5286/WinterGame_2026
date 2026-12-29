#pragma once
#include "Game/GameObjects/Character/Character.h"
#include "Utility/Vector2.h"
#include "Game/SpecialNodes.h"
#include <array>
#include <deque>

class Model;
class Camera;
class HackingManager;
class GameObjectManager;
class HackingTargetUI;
class PlayerInfoUI;
class MiniDrone;

class Player :
    public Character
{
public:
	enum class AnimationID
	{
		Idle,
		Jog,
		Run,
		Jump,
		Fall,
		Land,
		Hover,
		DodgeForward,
		AimIdle,
		AimFire,
		AimWalkForward,
		AimWalkBackward,
		AimWalkLeft,
		AimWalkRight,
		AimWalkForwardLeft,
		AimWalkForwardRight,
		AimWalkBackwardLeft,
		AimWalkBackwardRight,
		Hit,
		Death,

		Num
	};

	static constexpr const wchar_t* kAnimNames[static_cast<int>(AnimationID::Num)] = {
		L"Player|Idle",
		L"Player|Jog",
		L"Player|Run",
		L"Player|Jump",
		L"Player|Fall",
		L"Player|Land",
		L"Player|Hover",
		L"Player|DodgeForward",
		L"Player|AimIdle",
		L"Player|AimFire",
		L"Player|AimWalkForward",
		L"Player|AimWalkBackward",
		L"Player|AimWalkLeft",
		L"Player|AimWalkRight",
		L"Player|AimWalkForwardLeft",
		L"Player|AimWalkForwardRight",
		L"Player|AimWalkBackwardLeft",
		L"Player|AimWalkBackwardRight",
		L"Player|HitReact",
		L"Player|Death"
	};

	// プレイヤーができる操作(チュートリアルで、まだ教えていない操作を止めるために使う)
	enum class Ability
	{
		Move,
		Dash,
		Jump,
		Hover,
		Dodge,
		Aim,
		Shoot,
		Hack,

		Num
	};

	// 特殊ノードの種類と所持数を意味する構造体
	struct HaveSpecialNode
	{
		SpecialNodes::Type type = SpecialNodes::Type::None;
		int num = 0;
	};

	// 持てる特殊ノードの種類の上限
	static constexpr int kMaxSpecialNodeTypes = 2;
	// 持てる特殊ノードの種類ごとの上限
	static constexpr int kMaxSpecialNodeCount = 2;

public:
    Player();
    ~Player() override;

    void Init() override;
    void Update() override;
    void Draw() override;

	void OnHitAttack(const CollisionManager::AttackInfo& info) override;

    void SetCamera(std::weak_ptr<Camera> pCamera) { m_pCamera = pCamera; }
	void SetHackingManager(std::weak_ptr<HackingManager> pHackingManager) { m_pHackingManager = pHackingManager; }
	void SetGameObjectManager(std::weak_ptr<GameObjectManager> pGameObjectManager) { m_pGameObjectManager = pGameObjectManager; }

    bool IsAim() const { return m_isAim; }
	bool IsRun() const { return m_isRun; }
	// 回避中かどうか
	bool IsDodging();

	// 操作ごとに、できるかどうかを切り替える(最初はすべてできる)
	void SetAbilityEnable(Ability ability, bool isEnable);
	bool IsAbilityEnable(Ability ability) const;

	void SetAmmoMax();

	int GetMaxHP() const;

	// 攻撃を受けた回数
	int GetDamagedNum() const { return m_damagedNum; }

	int GetAmmo() const { return m_ammo; }
	int GetMaxAmmo() const;

	float GetThruster() const { return m_thruster; }
	float GetMaxThruster() const;

	void SetAngle(float angle);
	void SetDefaultPos(const Vector3& pos);
	// 指定した位置に、指定した向きで止まった状態で移動させる
	void Warp(const Vector3& pos, float angle);

	void OnActiveTrigger();

	// 特殊ノードを追加する
	bool AddSpecialNode(SpecialNodes::Type type, int count);
	// 特殊ノードを一回使う
	bool UseSpecialNode(SpecialNodes::Type type);
	// 盤面に出す特殊ノードの種類
	std::vector<SpecialNodes::Type> GetSpecialNodeTypes() const;
	// 盤面の更新が必要か判定するための番号
	int GetSpecialNodeVersion() const { return m_specialNodeVersion; }
	// 特殊ノードの種類と数を返す
	const std::deque<HaveSpecialNode>& GetHaveSpecialNodes() const { return m_specialNodes; }

private:	// プレイヤーだけが使う関数
	void UpdateAnimation();
	void UpdateAim();
	void UpdateThruster();
	// スラスターを消費するときに呼ぶ関数
	void UseThruster(float usedChargeValue);
	/// <summary>
	/// スラスターを消費するステートに遷移する関数。スラスターがないときは遷移しない
	/// </summary>
	/// <returns>true:遷移した / false:スラスターが無いため遷移しなかった</returns>
	bool ChangeStateDodge();
	bool ChangeStateHover();

	// エイム・射撃・ハッキングができる状態か(操作不可・被弾中・死亡中はできない)
	bool CanAction();
	std::shared_ptr<GameObject> FindNearestVisibleHackable(Vector2& screenPos);

	// ボス部屋に入った時に呼ばれる関数
	void OnEnterBossArea();

private:
    std::unique_ptr<Model> m_pModel;
    std::weak_ptr<Camera> m_pCamera;
	std::weak_ptr<HackingManager> m_pHackingManager;
	std::weak_ptr<GameObjectManager> m_pGameObjectManager;
	std::shared_ptr<PlayerInfoUI> m_pPlayerInfoUI = nullptr;
    float m_angle = 0.0f;

    bool m_isAim = false;
	bool m_isRun = false;

	float m_aimStartAngle = 0.0f;
	float m_aimStartFrame = 0;

	std::unique_ptr<Model> m_pGunModel;
	int m_haveGunFrameIndex = -1;

	std::shared_ptr<HackingTargetUI> m_pHackingTargetUI = nullptr;

	float m_shotIntervalFrame = 0;
	bool m_isShooting = false;

	float m_thruster;
	// スラスターを最後に使用してから何フレーム経過したか
	float m_thrusterRechargeFrame = 0;

	// 残弾数
	int m_ammo;
	// 最後に弾を撃ってから何フレーム経過したか
	float m_ammoRechargeFrame = 0.0f;
	float m_ammoRechargeInterval = 0.0f;

	float m_triggerFrame = 0.0f;

	// 攻撃を受けた回数(リザルト画面で使う)
	int m_damagedNum = 0;

	// 初期位置
	Vector3 m_defaultPos;

	// 特殊ノード関係
	// 盤面のバージョン
	int m_specialNodeVersion = 0;	// 盤面に出る種類が変わるたびに+1
	// 所持している特殊ノード
	std::deque<HaveSpecialNode> m_specialNodes;

	std::shared_ptr<MiniDrone> m_pDrone = nullptr;

	bool m_isCanControl = true;

	// 操作ごとの、できるかどうか(コンストラクタですべてtrueにする)
	std::array<bool, static_cast<int>(Ability::Num)> m_isAbilityEnables;

	// プレイヤーのステートがプレイヤーの状態を変更したいときもあるためfriend
	// PlayerStateがPlayerのどのメンバを使っていいか判定する
	friend class PlayerState;
};