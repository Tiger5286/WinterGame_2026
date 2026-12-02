#include "Crasher.h"
#include "Components/Collider/CapsuleCollider.h"
#include "Components/Physics.h"
#include "Components/Hitbox/Hitbox.h"
#include "Components/Hackable.h"
#include "Components/State/StateMachine.h"
#include "Components/Transform.h"
#include "Components/Animator/SimpleAnimator.h"
#include "System/ServiceLocator.h"
#include "System/UIManager.h"
#include "Game/CollisionManager.h"
#include "Game/UI/EnemyHPUI.h"
#include "Resource/ResourceManager.h"
#include "Resource/Model.h"
#include "State/CrasherStateIdle.h"
#include "State/CrasherStateMove.h"
#include "State/CrasherStateDeath.h"

namespace
{
	// 仮の値。モデルができたら大きさを合わせる
	constexpr float kColliderRadius = 100.0f;
	constexpr float kColliderHeight = 300.0f;

	const Vector3 kHackLocalPos = { 0.0f,80.0f,0.0f };
	// TODO : Crasher用のボードを作ったら差し替える(今は仮でWalkerのボードを使っている)
	constexpr const wchar_t* kHackBoardPath = L"data/hackBoard/walkerBoard.csv";

	const Vector3 kHPUIOffset = { 0.0f,180.0f,0.0f };
}

Crasher::Crasher(const SpawnContext::Info& info) :
	EnemyBase(info)
{
	AddComponent<Physics>();
	AddComponent<CapsuleCollider>(*GetComponent<Transform>(), kColliderRadius, kColliderHeight);
	AddComponent<Hitbox>();
	AddComponent<Hackable>();
	AddComponent<StateMachine<Crasher>>(*this);
	AddComponent<SimpleAnimator>();
	m_tag = Tag::Enemy;
}

Crasher::~Crasher()
{
}

void Crasher::Init()
{
	ServiceLocator::GetInstance().GetCollisionManager().Register(shared_from_this());

	GetComponent<Physics>()->Init(GetComponent<Transform>(), GetComponent<CapsuleCollider>());

	m_pModel = ResourceManager::GetInstance().DuplicateModel(L"Crasher");
	GetComponent<SimpleAnimator>()->Init(m_pModel.get());

	auto stateMachine = GetComponent<StateMachine<Crasher>>();
	stateMachine->ChangeState(std::make_unique<CrasherStateMove>(*this));

	Hackable::Info hackableInfo;
	hackableInfo.func = [this](Hackable::HackedData data) { OnHacked(data); };
	hackableInfo.hackLocalPos = kHackLocalPos;
	GetComponent<Hackable>()->SetInfo(hackableInfo);
	GetComponent<Hackable>()->LoadData(kHackBoardPath);
	GetComponent<Hackable>()->Init();

	SetHitbox();

	m_hp = kMaxHp;
	m_pHPUI = std::make_shared<EnemyHPUI>();
	UIManager::GetInstance().AddUI(m_pHPUI);
}

void Crasher::Update()
{
	const float ts = GetTimeScale();

	GetComponent<StateMachine<Crasher>>()->Update();

	// 死亡中はコライダーが無効で床と押し戻しされないため、物理を止める
	if (!IsDying())
	{
		GetComponent<Physics>()->Update(ts);
	}

	GetComponent<Hackable>()->Update(ts);

	// モデルができたらTransformに合わせる
	if (m_pModel)
	{
		m_pModel->SetTransform(*GetComponent<Transform>());
	}

	EnemyHPUI::Info info;
	info.uiPos = GetComponent<Transform>()->pos + kHPUIOffset;
	info.nowHP = m_hp;
	info.maxHP = kMaxHp;
	m_pHPUI->SetInfo(info);

	GetComponent<Hitbox>()->Update();
	GetComponent<SimpleAnimator>()->Update(ts);
}

void Crasher::Draw()
{
	if (m_pModel)
	{
		m_pModel->Draw();
	}
	GetComponent<StateMachine<Crasher>>()->Draw();
#ifdef _DEBUG
	GetComponent<CapsuleCollider>()->Draw();
	GetComponent<Hitbox>()->Draw();
#endif
}

bool Crasher::IsDying()
{
	return GetComponent<StateMachine<Crasher>>()->GetState<CrasherStateDeath>() != nullptr;
}

void Crasher::Death()
{
	GetComponent<StateMachine<Crasher>>()->ChangeState(std::make_unique<CrasherStateDeath>(*this));
}

void Crasher::OnHacked(Hackable::HackedData data)
{
	EnemyBase::OnHacked(data);
	// TODO : ハックされた時の処理
}

void Crasher::SetHitbox()
{
	// TODO : モデルができたら、フレームに合わせてヒットボックスを追加する
}
