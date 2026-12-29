#include "Player.h"
#include "Resource/ResourceManager.h"
#include "System/PadInput.h"
#include "Game/GameObjects/Camera/Camera.h"
#include "Utility/MyLib.h"
#include "State/PlayerStateIdle.h"
#include "State/PlayerStateHit.h"
#include "State/PlayerStateDeath.h"
#include "State/PlayerStateMove.h"
#include "State/PlayerStateDodge.h"
#include "State/PlayerStateHover.h"
#include "Components/Animator/Animator.h"
#include "Components/Physics.h"
#include "Components/State/StateMachine.h"
#include "Components/Transform.h"
#include "Components/Collider/CapsuleCollider.h"
#include "Resource/Model.h"
#include "System/ServiceLocator.h"
#include "Game/CollisionManager.h"
#include "Game/GameObjectManager.h"
#include "Game/HackingManager.h"
#include <cmath>
#include "Game.h"
#include "Components/Hackable.h"
#include "Game/UI/HackingTargetUI.h"
#include "System/UIManager.h"
#include "Game/UI/PlayerInfoUI.h"
#include "System/KeyboardInput.h"
#include "Game/GameObjects/MiniDrone.h"
#include "System/EffectManager.h"
#include "System/EventManager.h"

namespace
{
	constexpr float kColliderRadius = 30.0f;
	constexpr float kColliderHeight = 180.0f;

	// エイムしたときにカメラの向きに合わせるのにかかる時間
	constexpr int kAimStartFrame = 10;

	constexpr const wchar_t* kHaveGunFrameName = L"mixamorig:RightHand";
	constexpr float kGunScale = 0.25f;

	constexpr int kShotInterval = 16;

	// ハッキング可能距離
	constexpr float kCanHackingDist = 1500.0f;

	constexpr int kMaxHp = 1000;

	constexpr float kMaxThruster = 100.0f;

	// スラスターを使用してから回復し始めるまでの時間
	constexpr int kStartThrusterRechargeFrame = 60;

	// スラスターが毎フレームいくつ回復するか	最大量 / 最大まで回復する秒数 / 1秒のフレーム数
	constexpr float kThrusterRechargePerSecond = kMaxThruster / 5.0f / 60.0f;

	constexpr int kMaxAmmo = 20;
	// 弾を撃ってから回復し始めるまでの時間
	constexpr int kStartAmmoRechargeFrame = 60;
	// 何フレームごとに弾が回復するか
	constexpr int kAmmoRechargeInterval = 30;

	// トリガーノードの効果持続時間
	constexpr int kTriggerFrame = 60 * 5;
	// トリガーノード発動時の連射速度の上昇率
	constexpr float kTriggerRate = 2.0f;

	constexpr int kShotDamage = 50;

	// 銃口のローカル位置
	const Vector3 kGunMuzzleLocal = { 0.0f,35.0f,-224.0f };
}

Player::Player() :
	m_thruster(kMaxThruster),
	m_ammo(kMaxAmmo)
{
	m_isAbilityEnables.fill(true);
	AddComponent<Animator>();
	AddComponent<Physics>();
	AddComponent<StateMachine<Player>>(*this);
	AddComponent<CapsuleCollider>(*GetComponent<Transform>(), kColliderRadius, kColliderHeight);
	m_tag = Tag::Player;
}

Player::~Player()
{
}

void Player::Init()
{
	// CollisionManagerに登録
	ServiceLocator::GetInstance().GetCollisionManager().Register(shared_from_this());

	// physicsを初期化
	GetComponent<Physics>()->Init(GetComponent<Transform>(), GetComponent<CapsuleCollider>());

	// モデルを取得してアニメーションを初期化
	m_pModel = ResourceManager::GetInstance().DuplicateModel(L"PlayerModel");
	auto animator = GetComponent<Animator>();
	animator->Init(m_pModel.get());
	for (const auto& name : kAnimNames)	// アニメーションを追加
	{
		bool isLoop = true;
		if (name == kAnimNames[static_cast<int>(Player::AnimationID::Jump)] ||
			name == kAnimNames[static_cast<int>(Player::AnimationID::Land)] ||
			name == kAnimNames[static_cast<int>(Player::AnimationID::DodgeForward)] ||
			name == kAnimNames[static_cast<int>(Player::AnimationID::Hit)] ||
			name == kAnimNames[static_cast<int>(Player::AnimationID::Death)])
			isLoop = false;
		animator->AddAnimation(name, 0.5f, isLoop);
	}
	// 銃のモデルを取得して初期化
	m_pGunModel = ResourceManager::GetInstance().DuplicateModel(L"GunModel");

	m_haveGunFrameIndex = MV1SearchFrame(m_pModel->GetHandle(), kHaveGunFrameName);
	assert(m_haveGunFrameIndex != -1);

	// ステートを初期化
	auto stateMachine = GetComponent<StateMachine<Player>>();
	stateMachine->ChangeState(std::make_unique<PlayerStateIdle>(*this));

	m_pHackingTargetUI = std::make_shared<HackingTargetUI>();
	UIManager::GetInstance().AddUI(m_pHackingTargetUI);

	std::shared_ptr<Player> pThis = std::static_pointer_cast<Player>(shared_from_this());
	m_pPlayerInfoUI = std::make_shared<PlayerInfoUI>(pThis);
	UIManager::GetInstance().AddUI(m_pPlayerInfoUI);

	// HPを初期化
	m_hp = kMaxHp;

	m_ammoRechargeInterval = kAmmoRechargeInterval;

	m_pDrone = std::make_shared<MiniDrone>(std::static_pointer_cast<Player>(shared_from_this()), m_pHackingManager.lock());
	m_pGameObjectManager.lock()->Add(m_pDrone);

	EventManager::GetInstance().Register(L"BossAreaEnter", [this]() {OnEnterBossArea(); }, shared_from_this());
	EventManager::GetInstance().Register(L"BossAppearEnd", [this]() {m_isCanControl = true; }, shared_from_this());
}

void Player::Update()
{
	const float ts = GetTimeScale();

	auto& input = PadInput::GetInstance();

	Transform& transform = *GetComponent<Transform>();

	UpdateAim();

#ifdef _DEBUG
	// Hキーで HPを1にする(死亡中は復活させない)
	if (CheckHitKey(KEY_INPUT_H) && m_hp > 0)
	{
		m_hp = 1;
	}
#endif

	// ステートを更新
	GetComponent<StateMachine<Player>>()->Update();

	// スラスターを更新
	UpdateThruster();

	// 視界の中心に近い敵を保存(行動できないときは対象なし)
	Vector2 screenPos;
	std::shared_ptr<GameObject> target = nullptr;
	if (CanAction())
	{
		target = FindNearestVisibleHackable(screenPos);
	}

	// ハッキング対象を示すUIを更新
	const bool canHack = IsAbilityEnable(Ability::Hack);
	if (target && canHack)
	{
		HackingTargetUI::Info info;
		info.screenPos = screenPos;
		m_pHackingTargetUI->SetInfo(info);
		m_pHackingTargetUI->SetIsVisible(true);
	}
	else
	{
		m_pHackingTargetUI->SetIsVisible(false);
	}

	// トリガーノードの持続時間を減らす
	m_triggerFrame -= ts;
	if (m_triggerFrame < 0.0f)
	{
		m_triggerFrame = 0.0f;
	}

	// 射撃の間隔
	if (m_shotIntervalFrame > 0)
	{
		float rate = 1.0f;
		if (m_triggerFrame > 0)
		{
			rate = kTriggerRate;
		}
		m_shotIntervalFrame -= ts * rate;
		m_shotIntervalFrame = (std::max)(m_shotIntervalFrame, 0.0f);
	}

	// 弾回復
	m_ammoRechargeFrame += ts;
	if (m_ammoRechargeFrame >= kStartAmmoRechargeFrame)
	{
		m_ammoRechargeInterval -= ts;
		if (m_ammoRechargeInterval <= 0)
		{
			m_ammoRechargeInterval = kAmmoRechargeInterval;
			m_ammo++;
			if (m_ammo > kMaxAmmo)
			{
				m_ammo = kMaxAmmo;
			}
		}
	}

	// 射撃
	if (CanAction() && IsAbilityEnable(Ability::Shoot) && input.IsPressedTrigger(PadInput::LR::Right))
	{
		if (m_shotIntervalFrame == 0 && m_ammo > 0)
		{
			const Vector3 cameraPos = m_pCamera.lock()->GetComponent<Transform>()->pos;
			const Vector3& cameraTargetPos = m_pCamera.lock()->GetCameraTargetPos();
			Vector3 vec = cameraTargetPos - cameraPos;
			vec.Normalize();
			vec *= 2000;
			Vector3 end = cameraPos + vec;

			CollisionManager::ShotInfo shotInfo;
			shotInfo.damage = kShotDamage;
			ServiceLocator::GetInstance().GetCollisionManager().CheckCollShot(cameraPos, end, shotInfo);

			// 反動
			m_pCamera.lock()->AddRecoil(Vector2(-0.02f, 0.0f));

			m_shotIntervalFrame = kShotInterval;
			m_ammo--;

			// エフェクト
			MATRIX handWorld = MV1GetFrameLocalWorldMatrix(m_pModel->GetHandle(), m_haveGunFrameIndex);
			const MATRIX gunScale = MGetScale(VGet(kGunScale, kGunScale, kGunScale));
			const MATRIX gunRotX = MGetRotX(DX_PI_F / 2);
			const MATRIX gunRotY = MGetRotY(DX_PI_F / 2);
			const MATRIX gunRotZ = MGetRotZ(DX_PI_F / 180 * 10);
			const MATRIX gunTrans = MGetTranslate(Vector3(0, 10, 0));
			MATRIX gunLocal = gunScale;
			gunLocal = MMult(gunLocal, gunRotX);
			gunLocal = MMult(gunLocal, gunRotY);
			gunLocal = MMult(gunLocal, gunRotZ);
			gunLocal = MMult(gunLocal, gunTrans);
			const MATRIX gunWorld = MMult(gunLocal, handWorld);
			const Vector3 muzzleLocal(0.0f, 35.0f, -224.0f);
			const Vector3 muzzleWorld = Vector3::FromDxLib(VTransform(muzzleLocal, gunWorld));
			Vector3 dir = Vector3::FromDxLib(VTransformSR(Vector3::Back(), gunWorld)).Normalized();
			const float rotZ = asinf(dir.y);
			const float rotY = atan2f(-dir.z, dir.x);
			int handle = EffectManager::GetInstance().PlayEffect(L"ShotEffect", muzzleWorld);
			SetRotationPlayingEffekseer3DEffect(handle, 0.0f, rotY, rotZ);
		}
		m_isShooting = true;
		m_ammoRechargeFrame = 0;
		m_ammoRechargeInterval = kAmmoRechargeInterval;
	}
	else
	{
		m_isShooting = false;
	}

	// エイムしているときのみ
	if (m_isAim)
	{
		// ハッキング対象があればハッキングマネージャーに渡す
		m_pHackingManager.lock()->SetTarget(canHack ? target : nullptr);
		// ハッキング対象の位置をカメラに知らせる
		if (target)
		{
			Vector3 targetPos = target->GetComponent<Transform>()->pos + target->GetComponent<Hackable>()->GetHackLocalPos();
			m_pCamera.lock()->SetTargetObjectPos(targetPos);
		}
		else
		{
			m_pCamera.lock()->SetTargetObjectPos(std::nullopt);
		}
	}
	else	// エイムしていない時はハッキング対象の位置をカメラに知らせない
	{
		m_pCamera.lock()->SetTargetObjectPos(std::nullopt);
	}

	// エイムまたは射撃しているときは向きをカメラの向きに固定する
	if (m_isAim || m_isShooting)
	{
		m_angle = m_pCamera.lock()->GetComponent<Transform>()->rot.y - DX_PI_F;
		m_isRun = false;

		m_aimStartFrame += ts;
		if (m_aimStartFrame > kAimStartFrame)
		{
			m_aimStartAngle = m_angle;
		}
		float diff = MyLib::GetAngleDiff(m_angle, m_aimStartAngle);
		float rate = m_aimStartFrame / kAimStartFrame;
		transform.rot.y = m_aimStartAngle + diff * rate;

		// モデルの向きを更新
		float cameraRotX = m_pCamera.lock()->GetComponent<Transform>()->rot.x;
		GetComponent<Animator>()->SetAimAngle(-cameraRotX);
	}
	else
	{
		m_aimStartFrame = 0;
		GetComponent<Animator>()->SetAimAngle(0.0f);
		m_pHackingManager.lock()->SetTarget(nullptr);
	}

	// physicsの更新
	GetComponent<Physics>()->Update(ts);

	// 奈落に落ちたら初期位置に戻す
	if (transform.pos.y < -2000.0f)
	{
		transform.pos = m_defaultPos;
	}

	// 向きを更新
	float diff = MyLib::GetAngleDiff(m_angle, transform.rot.y);
	transform.rot.y += diff * 0.1f;

	// モデルの行列を更新
	m_pModel->SetTransform(transform);

	// アニメーションを更新
	UpdateAnimation();

#ifdef _DEBUG
	auto& keyboard = KeyboardInput::GetInstance();
	if (keyboard.IsTriggerd(KEY_INPUT_1))
	{
		AddSpecialNode(SpecialNodes::Type::Trigger,2);
	}
	if (keyboard.IsTriggerd(KEY_INPUT_2))
	{
		AddSpecialNode(SpecialNodes::Type::Critical,2);
	}
	if (keyboard.IsTriggerd(KEY_INPUT_3))
	{
		UseSpecialNode(SpecialNodes::Type::Trigger);
	}
	if (keyboard.IsTriggerd(KEY_INPUT_4))
	{
		UseSpecialNode(SpecialNodes::Type::Critical);
	}
#endif
}

void Player::Draw()
{
	// モデルを描画
	m_pModel->Draw();
	GetComponent<StateMachine<Player>>()->Draw();	// ステートに描画したい内容があったら描画

	// エイムしているときのみ銃を描画
	if (m_isAim || m_isShooting)
	{
		MATRIX handWorld = MV1GetFrameLocalWorldMatrix(m_pModel->GetHandle(), m_haveGunFrameIndex);

		const MATRIX gunScale = MGetScale(VGet(kGunScale, kGunScale, kGunScale));
		const MATRIX gunRotX = MGetRotX(DX_PI_F / 2);
		const MATRIX gunRotY = MGetRotY(DX_PI_F / 2);
		const MATRIX gunRotZ = MGetRotZ(DX_PI_F / 180 * 10);
		const MATRIX gunTrans = MGetTranslate(Vector3(0, 10, 0));

		MATRIX gunLocal = gunScale;
		gunLocal = MMult(gunLocal, gunRotX);
		gunLocal = MMult(gunLocal, gunRotY);
		gunLocal = MMult(gunLocal, gunRotZ);
		gunLocal = MMult(gunLocal, gunTrans);
		const MATRIX gunWorld = MMult(gunLocal, handWorld);

		MV1SetMatrix(m_pGunModel->GetHandle(), gunWorld);
		m_pGunModel->Draw();

		

#ifdef _DEBUG
		//// 銃口から線を描画
		//const Vector3 cameraPos = m_pCamera.lock()->GetComponent<Transform>()->pos;
		//const Vector3& target = m_pCamera.lock()->GetTargetPos();
		//Vector3 vec = target - cameraPos;
		//vec.Normalize();
		//vec *= 2000;
		//Vector3 end = cameraPos + vec;
		//auto result = ServiceLocator::GetInstance().GetCollisionManager().RayCast(cameraPos, end);
		//if (result.isHit)
		//{
		//	const Vector3 muzzleLocal(0.0f, 35.0f, -224.0f);
		//	const Vector3 muzzleWorld = Vector3::FromDxLib(VTransform(muzzleLocal, gunWorld));
		//	DrawLine3D(muzzleWorld, result.hitPos, 0xff0000);
		//}
#endif
	}

#ifdef _DEBUG
	GetComponent<CapsuleCollider>()->Draw();
	Vector3 pos = GetComponent<Transform>()->pos;
	Vector3 vel = GetComponent<Physics>()->m_vel;
	Vector3 acc = GetComponent<Physics>()->m_accel;
	DrawFormatString(100, 100, 0xff0000, L"Player:vel x:%.1f,y:%.1f,z:%.1f", vel.x, vel.y, vel.z);
	DrawFormatString(100, 100 + 16, 0xff0000, L"Player:acc x:%.1f,y:%.1f,z:%.1f", acc.x, acc.y, acc.z);
	DrawFormatString(100, 100 + 16 * 2, 0xff0000, L"Direction8:%d", static_cast<int>(PadInput::GetInstance().GetStickDirection8(PadInput::LR::Left)));
	DrawFormatString(100, 100 + 16 * 3, 0xff0000, L"Player:HP %d/%d (Hキーで1にする)", m_hp, kMaxHp);
	DrawFormatString(100, 100 + 16 * 4, 0xff0000, L"Thruster: %.2f/%.2f", m_thruster, kMaxThruster);
	DrawFormatString(100, 100 + 16 * 5, 0xff0000, L"Ammo: %d/%d", m_ammo, kMaxAmmo);
	DrawFormatString(100, 100 + 16 * 6, 0xff0000, L"Player:pos x:%.1f,y:%.1f,z:%.1f", pos.x, pos.y, pos.z);
	DrawFormatString(100, 100 + 16 * 7, 0xff0000, L"Trigger : %.1f", m_triggerFrame);
	for (int i = 0; i < m_specialNodes.size(); i++)
	{
		DrawFormatString(100, 100 + 16 * (8 + i), 0xff0000, L"SpecialNode:%d,%d", m_specialNodes[i].type, m_specialNodes[i].num);
	}
	DrawFormatString(100, 100 + 16 * 11, 0xff0000, L"SpecialNodeVersion:%d", m_specialNodeVersion);
#endif
}

void Player::OnHitAttack(const CollisionManager::AttackInfo& info)
{
	// HPが0なら処理しない
	if (m_hp <= 0) return;

	auto stateMachine = GetComponent<StateMachine<Player>>();

	// 回避中は処理しない
	if (stateMachine->GetState<PlayerStateDodge>()) return;
	// 被弾中は処理しない
	if (stateMachine->GetState<PlayerStateHit>()) return;

	m_hp -= info.damage;
	m_damagedNum++;

	if (m_hp <= 0)
	{
		m_hp = 0;
		stateMachine->ChangeState(std::make_unique<PlayerStateDeath>(*this));
	}
	else
	{
		stateMachine->ChangeState(std::make_unique<PlayerStateHit>(*this));
	}
}

void Player::SetAmmoMax()
{
	m_ammo = kMaxAmmo;
}

int Player::GetMaxHP() const
{
	return kMaxHp;
}

int Player::GetMaxAmmo() const
{
	return kMaxAmmo;
}

float Player::GetMaxThruster() const
{
	return kMaxThruster;
}

void Player::UpdateAnimation()
{
	auto state = GetComponent<StateMachine<Player>>()->GetState<PlayerState>();
	PlayerState::ID stateID = GetComponent<StateMachine<Player>>()->GetState<PlayerState>()->GetID();
	auto animator = GetComponent<Animator>();
	auto physics = GetComponent<Physics>();
	// 上下別に再生可能なステートかつエイム中のときだけ上下別アニメーションを再生する
	const bool canSplitBody = (m_isAim || m_isShooting) && state->CanSplitBody();
	animator->SetSplitBody(canSplitBody);

	std::function playShotAnim = [this, animator]() {
		if (m_isAim)
		{
			if (m_isShooting)
			{
				animator->Play(kAnimNames[static_cast<int>(AnimationID::AimFire)], Animator::Layer::UpperBody);
			}
			else
			{
				animator->Play(kAnimNames[static_cast<int>(AnimationID::AimIdle)], Animator::Layer::UpperBody);
			}
		}
		else if (m_isShooting)
		{
			animator->Play(kAnimNames[static_cast<int>(AnimationID::AimFire)], Animator::Layer::UpperBody);
		}
		};

	switch (stateID)
	{
	case PlayerState::ID::Idle:
		// 全身は通常待機
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Idle)], Animator::Layer::FullBody);
		// 上下別アニメーションはエイム待機
		playShotAnim();
		animator->Play(kAnimNames[static_cast<int>(AnimationID::AimIdle)], Animator::Layer::LowerBody);
		break;
	case PlayerState::ID::Move:
	{
		// 全身は走るか歩くかで切り替え
		if (physics->GetSquaredMoveSpeed() > PlayerStateMove::kMaxJogSpeed * PlayerStateMove::kMaxJogSpeed)
		{
			animator->Play(kAnimNames[static_cast<int>(AnimationID::Run)], Animator::Layer::FullBody);
		}
		else
		{
			animator->Play(kAnimNames[static_cast<int>(AnimationID::Jog)], Animator::Layer::FullBody);
		}
		// 上下別アニメーションはエイム中のときだけ切り替え
		const auto direction = PadInput::GetInstance().GetStickDirection8(PadInput::LR::Left);
		AnimationID animation = AnimationID::AimIdle;
		switch (direction)
		{
		case PadInput::Direction8::Right:
			animation = AnimationID::AimWalkRight;
			break;
		case PadInput::Direction8::UpRight:
			animation = AnimationID::AimWalkForwardRight;
			break;
		case PadInput::Direction8::Up:
			animation = AnimationID::AimWalkForward;
			break;
		case PadInput::Direction8::UpLeft:
			animation = AnimationID::AimWalkForwardLeft;
			break;
		case PadInput::Direction8::Left:
			animation = AnimationID::AimWalkLeft;
			break;
		case PadInput::Direction8::DownLeft:
			animation = AnimationID::AimWalkBackwardLeft;
			break;
		case PadInput::Direction8::Down:
			animation = AnimationID::AimWalkBackward;
			break;
		case PadInput::Direction8::DownRight:
			animation = AnimationID::AimWalkBackwardRight;
			break;
		case PadInput::Direction8::None:
			break;
		}
		playShotAnim();
		animator->Play(kAnimNames[static_cast<int>(animation)], Animator::Layer::LowerBody);
		break;
	}
	case PlayerState::ID::Jump:
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Jump)], Animator::Layer::FullBody);
		playShotAnim();
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Jump)], Animator::Layer::LowerBody);
		break;
	case PlayerState::ID::Fall:
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Fall)], Animator::Layer::FullBody);
		playShotAnim();
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Fall)], Animator::Layer::LowerBody);
		break;
	case PlayerState::ID::Land:
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Land)], Animator::Layer::FullBody);
		playShotAnim();
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Land)], Animator::Layer::LowerBody);
		break;
	case PlayerState::ID::Hover:
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Hover)], Animator::Layer::FullBody);
		playShotAnim();
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Hover)], Animator::Layer::LowerBody);
		break;
	case PlayerState::ID::Dodge:
		// 全身
		animator->Play(kAnimNames[static_cast<int>(AnimationID::DodgeForward)],Animator::Layer::FullBody);
		// 上下別
		playShotAnim();
		animator->Play(kAnimNames[static_cast<int>(AnimationID::DodgeForward)], Animator::Layer::LowerBody);
		break;
	case PlayerState::ID::Hit:
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Hit)], Animator::Layer::FullBody);
		break;
	case PlayerState::ID::Death:
		animator->Play(kAnimNames[static_cast<int>(AnimationID::Death)], Animator::Layer::FullBody);
		break;
	}
	animator->Update(GetTimeScale());
}

void Player::UpdateAim()
{
	auto& input = PadInput::GetInstance();
	// 行動できないときはエイムしない
	if (!CanAction() || !IsAbilityEnable(Ability::Aim))
	{
		m_isAim = false;
		return;
	}
	if (input.IsTriggeredTrigger(PadInput::LR::Left))
	{
		m_aimStartAngle = m_angle;
	}
	if (input.IsPressedTrigger(PadInput::LR::Left))
	{
		m_isAim = true;
	}
	else
	{
		m_isAim = false;
	}
}

void Player::UpdateThruster()
{
	const float ts = GetTimeScale();
	m_thrusterRechargeFrame += ts;

	if (m_thrusterRechargeFrame > kStartThrusterRechargeFrame)
	{
		m_thruster += kThrusterRechargePerSecond * ts;
		if (m_thruster > kMaxThruster)
		{
			m_thruster = kMaxThruster;
		}
	}
}

void Player::UseThruster(float usedChargeValue)
{
	m_thruster -= usedChargeValue;
	if (m_thruster < 0.0f)
	{
		m_thruster = 0.0f;
	}
	m_thrusterRechargeFrame = 0;
}

bool Player::ChangeStateDodge()
{
	if (!IsAbilityEnable(Ability::Dodge)) return false;

	if (m_thruster > 0)
	{
		GetComponent<StateMachine<Player>>()->ChangeState(std::make_unique<PlayerStateDodge>(*this));
		return true;
	}
	return false;
}

bool Player::ChangeStateHover()
{
	if (!IsAbilityEnable(Ability::Hover)) return false;

	if (m_thruster > 0)
	{
		GetComponent<StateMachine<Player>>()->ChangeState(std::make_unique<PlayerStateHover>(*this));
		return true;
	}
	return false;
}

bool Player::CanAction()
{
	// 操作できない間は行動できない
	if (!m_isCanControl) return false;
	auto state = GetComponent<StateMachine<Player>>()->GetState<PlayerState>();
	if (!state) return true;
	const PlayerState::ID stateID = state->GetID();
	return stateID != PlayerState::ID::Hit && stateID != PlayerState::ID::Death;
}

std::shared_ptr<GameObject> Player::FindNearestVisibleHackable(Vector2& screenPos)
{
	auto hackables = m_pGameObjectManager.lock()->GetHackables();

	if (hackables.empty()) return nullptr;

	std::shared_ptr<GameObject> nearestHackable = nullptr;

	float nearestDistSq = FLT_MAX;

	Vector2 centerPos = Vector2(Game::kScreenWidth / 2, Game::kScreenHeight / 2);

	for (auto& weakHackable : hackables)
	{
		auto hackable = weakHackable.lock();
		// nullptrなら次へ
		if (!hackable) continue;
		// ハッキングできない相手は除外
		if (!hackable->GetComponent<Hackable>()) continue;
		// 対象の中心位置を計算
		Vector3 targetPos = hackable->GetComponent<Transform>()->pos;
		targetPos += hackable->GetComponent<Hackable>()->GetHackLocalPos();
		// 視界の外にいる対象を除外
		if (CheckCameraViewClip(targetPos)) continue;

		// 一定距離より遠い対象は除外
		float distSq = (GetComponent<Transform>()->pos - targetPos).SquaredLength();
		if (distSq > kCanHackingDist * kCanHackingDist) continue;

		// 壁の向こうにいる対象は除外
		auto cameraPos = m_pCamera.lock()->GetComponent<Transform>()->pos;
		bool isHitPoly = ServiceLocator::GetInstance().GetCollisionManager().RayCast(cameraPos, targetPos, true).isHit;
		if (isHitPoly) continue;

		// ワールド座標をスクリーン座標に変換する
		Vector3 screenPos3d = Vector3::FromDxLib(ConvWorldPosToScreenPos(targetPos));
		Vector2 screenPos2d = { screenPos3d.x,screenPos3d.y };
		// 画面中央からの距離の2乗
		float screenDistSq = (screenPos2d - centerPos).SquaredLength();
		if (screenDistSq < nearestDistSq)
		{
			nearestDistSq = screenDistSq;
			nearestHackable = hackable;
			screenPos = screenPos2d;
		}
	}

	return nearestHackable;
}

void Player::OnEnterBossArea()
{
	m_isCanControl = false;
}

bool Player::AddSpecialNode(SpecialNodes::Type type, int count)
{
	// 落ちてる数が0以下なら拾えない
	if (count <= 0)
	{
		assert(false && "Player::AddSpecialNode() : 拾ったノードの数が0です");
		return false;
	}
	// 最大所持数を超えた数落ちてたら拾う数を上限までにする
	count = (std::min)(count, kMaxSpecialNodeCount);

	// 拾ったノードをすでに持っているかどうか調べる
	for (auto& specialNode : m_specialNodes)
	{
		if (type == specialNode.type)
		{
			// 所持数が上限なら拾えない(falseを返す)
			if (specialNode.num >= kMaxSpecialNodeCount)
			{
				return false;
			}
			else
			{
				specialNode.num += count;
				specialNode.num = (std::min)(specialNode.num, kMaxSpecialNodeCount);
				return true;
			}
		}
	}
	// 持っていない場合
	// 持っている種類の数が上限なら古い種類を捨てる
	if (m_specialNodes.size() >= kMaxSpecialNodeTypes)
	{
		m_specialNodes.pop_front();
	}
	// 新しい種類を一番後ろに足す
	m_specialNodes.push_back({ type,count });
	m_specialNodeVersion++;
	return true;
}

bool Player::UseSpecialNode(SpecialNodes::Type type)
{
	// 同じ種類を探す
	int i = 0;
	for (auto& specialNode : m_specialNodes)
	{
		// 見つけたら個数を一つ減らす
		if (type == specialNode.type)
		{
			specialNode.num--;
			// 無くなったら種類ごと消してバージョンを更新する
			if (specialNode.num <= 0)
			{
				m_specialNodes.erase(m_specialNodes.begin() + i);
				m_specialNodeVersion++;
			}
			// 消したらすぐreturnするので安全
			return true;
		}
		i++;
	}
	// 見つからなければ使えない(falseを返す)
	return false;
}

std::vector<SpecialNodes::Type> Player::GetSpecialNodeTypes() const
{
	std::vector<SpecialNodes::Type> specialNodes;
	for (const auto& specialNode : m_specialNodes)
	{
		specialNodes.push_back(specialNode.type);
	}
	return specialNodes;
}

bool Player::IsDodging()
{
	return GetComponent<StateMachine<Player>>()->GetState<PlayerStateDodge>() != nullptr;
}

void Player::SetAbilityEnable(Ability ability, bool isEnable)
{
	m_isAbilityEnables[static_cast<int>(ability)] = isEnable;
}

bool Player::IsAbilityEnable(Ability ability) const
{
	return m_isAbilityEnables[static_cast<int>(ability)];
}

void Player::SetAngle(float angle)
{
	m_angle = angle;
	GetComponent<Transform>()->rot.y = angle;
}

void Player::Warp(const Vector3& pos, float angle)
{
	auto transform = GetComponent<Transform>();
	transform->pos = pos;
	transform->rot.y = angle;
	m_angle = angle;
	GetComponent<Physics>()->m_vel = Vector3::Zero();
}

void Player::SetDefaultPos(const Vector3& pos)
{
	m_defaultPos = pos;
}

void Player::OnActiveTrigger()
{
	m_triggerFrame = kTriggerFrame;
}
