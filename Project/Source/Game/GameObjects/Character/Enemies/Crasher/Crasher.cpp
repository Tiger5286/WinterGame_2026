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
#include "Resource/Graph.h"
#include "State/CrasherStateIdle.h"
#include "State/CrasherStateMove.h"
#include "State/CrasherStateDeath.h"
#include "Game/GameObjects/Character/Player/Player.h"
#include <cmath>

namespace
{
	constexpr float kColliderRadius = 100.0f;
	constexpr float kColliderHeight = 300.0f;

	const Vector3 kHackLocalPos = { 0.0f,150.0f,0.0f };
	constexpr const wchar_t* kHackBoardPath = L"data/hackBoard/crasherBoard.csv";

	const Vector3 kHPUIOffset = { 0.0f,300.0f,0.0f };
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

	// ハッチのボーンと初期行列を取得する
	m_hatchFrame = MV1SearchFrame(m_pModel->GetHandle(), L"Crasher:BackHatch");
	m_defaultHatchMatrix = MV1GetFrameLocalMatrix(m_pModel->GetHandle(), m_hatchFrame);
}

void Crasher::Update()
{
	m_frame++;
	const float ts = GetTimeScale();

	GetComponent<StateMachine<Crasher>>()->Update();

	// 死亡中はコライダーが無効で床と押し戻しされないため、物理を止める
	if (!IsDying())
	{
		GetComponent<Physics>()->Update(ts);
	}

	auto hackable = GetComponent<Hackable>();
	hackable->Update(ts);
	// ハックが切れたら通常の見た目に戻す
	if (!hackable->IsHacked())
	{
		auto& resourceManager = ResourceManager::GetInstance();
		MV1SetTextureGraphHandle(m_pModel->GetHandle(), 0, resourceManager.GetGraph(L"NormalCrasherTex")->GetHandle(), false);
		MV1SetMaterialEmiColor(m_pModel->GetHandle(), 0, GetColorF(0.0f, 0.0f, 0.0f, 1.0f));
		// 弱点を無効にする
		if (m_weakPoint)
		{
			m_weakPoint->SetEnable(false);
		}
		// ハッチを閉じる
		m_targetHatchAngle = 0.0f;
		//MV1SetFrameUserLocalMatrix(m_pModel->GetHandle(), m_hatchFrame, m_defaultHatchMatrix);
	}

	// ハッチの開閉
	m_nowHatchAngle = std::lerp(m_nowHatchAngle, m_targetHatchAngle, 0.1f);
	MV1SetFrameUserLocalMatrix(m_pModel->GetHandle(), m_hatchFrame, MMult(MGetRotY(-m_nowHatchAngle), m_defaultHatchMatrix));

	m_pModel->SetTransform(*GetComponent<Transform>());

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
	// ハッチが開く
	m_targetHatchAngle = DX_PI_F;
	//MV1SetFrameUserLocalMatrix(m_pModel->GetHandle(), m_hatchFrame, MMult(MGetRotY(DX_PI_F), m_defaultHatchMatrix));

	// 弱点を有効にする
	if (m_weakPoint)
	{
		m_weakPoint->SetEnable(true);
	}

	// 見た目をハックされたものに変える
	MV1SetTextureGraphHandle(m_pModel->GetHandle(), 0, ResourceManager::GetInstance().GetGraph(L"HackedCrasherTex")->GetHandle(), false);
	MV1SetMaterialEmiColor(m_pModel->GetHandle(), 0, GetColorF(0.5f, 0.5f, 0.5f, 1.0f));
	// プレイヤーの弾を回復させる
	m_pPlayer.lock()->SetAmmoMax();
}

void Crasher::SetHitbox()
{
	// ヒットボックスの初期化(サイズは仮。デバッグ表示を見ながら調整する)
	auto hitbox = GetComponent<Hitbox>();
	// 頭
	HitboxSphere::Info sphere;
	sphere.frameName = L"Crasher:Head";
	sphere.radius = 30.0f;
	sphere.pModel = m_pModel.get();
	sphere.isWeakPoint = false;
	hitbox->AddCollider(sphere);
	// 背中のコア(弱点)を設定する
	sphere.frameName = L"Crasher:BackCore";
	sphere.radius = 20.0f;
	sphere.isWeakPoint = true;
	m_weakPoint = hitbox->AddCollider(sphere);
	// 右拳
	sphere.frameName = L"Crasher:RightHand";
	sphere.radius = 45.0f;
	sphere.isWeakPoint = false;
	hitbox->AddCollider(sphere);
	// 左拳
	sphere.frameName = L"Crasher:LeftHand";
	hitbox->AddCollider(sphere);
	// 胴
	HitboxCapsule::Info capsule;
	capsule.bottomFrameName = L"Crasher:Hips";
	capsule.topFrameName = L"Crasher:Chest";
	capsule.radius = 60.0f;
	capsule.pModel = m_pModel.get();
	hitbox->AddCollider(capsule);
	// 右肩→肘
	capsule.bottomFrameName = L"Crasher:RightArm";
	capsule.topFrameName = L"Crasher:RightForeArm";
	capsule.radius = 30.0f;
	hitbox->AddCollider(capsule);
	// 右肘→手
	capsule.bottomFrameName = L"Crasher:RightForeArm";
	capsule.topFrameName = L"Crasher:RightHand";
	capsule.radius = 40.0f;
	hitbox->AddCollider(capsule);
	// 左肩→肘
	capsule.bottomFrameName = L"Crasher:LeftArm";
	capsule.topFrameName = L"Crasher:LeftForeArm";
	capsule.radius = 30.0f;
	hitbox->AddCollider(capsule);
	// 左肘→手
	capsule.bottomFrameName = L"Crasher:LeftForeArm";
	capsule.topFrameName = L"Crasher:LeftHand";
	capsule.radius = 40.0f;
	hitbox->AddCollider(capsule);
	// 右脚→膝
	capsule.bottomFrameName = L"Crasher:RightUpLeg";
	capsule.topFrameName = L"Crasher:RightLeg";
	capsule.radius = 25.0f;
	hitbox->AddCollider(capsule);
	// 右膝→足
	capsule.bottomFrameName = L"Crasher:RightLeg";
	capsule.topFrameName = L"Crasher:RightFoot";
	hitbox->AddCollider(capsule);
	// 左脚→膝
	capsule.bottomFrameName = L"Crasher:LeftUpLeg";
	capsule.topFrameName = L"Crasher:LeftLeg";
	hitbox->AddCollider(capsule);
	// 左膝→足
	capsule.bottomFrameName = L"Crasher:LeftLeg";
	capsule.topFrameName = L"Crasher:LeftFoot";
	hitbox->AddCollider(capsule);
}
