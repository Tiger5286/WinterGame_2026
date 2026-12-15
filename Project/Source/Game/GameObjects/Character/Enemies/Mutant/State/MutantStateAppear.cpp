#include "MutantStateAppear.h"
#include "../Mutant.h"
#include "MutantStateOrbit.h"
#include "Components/Physics.h"
#include "Components/State/StateMachine.h"
#include "Components/Animator/Animator.h"
#include "System/FadeManager.h"
#include "System/EventManager.h"
#include "System/EffectManager.h"
#include "Utility/MyLib.h"

namespace
{
	// フェードインを始めるまでの時間
	constexpr int kFadeInStartTime = 70;

	// アニメーションを始めるまでの時間
	constexpr int kAppearTime = 120;

	// 咆哮エフェクトを出すまでの時間(アニメーションの口を開くタイミングに合わせて調整する)
	constexpr int kRoarEffectTime = kAppearTime + 60;
}

MutantStateAppear::MutantStateAppear(Mutant& mutant) :
	MutantState(mutant)
{
}

MutantStateAppear::~MutantStateAppear()
{
}

void MutantStateAppear::Enter()
{
	m_owner.GetComponent<Physics>()->m_accel = Vector3::Zero();
	m_owner.GetComponent<Animator>()->Play(L"Mutant|Idle");
	m_frame = 0.0f;

	FadeManager::GetInstance().StartFadeOut();
}

void MutantStateAppear::Update()
{
	RotToPlayer();
	m_prevFrame = m_frame;
	m_frame += m_owner.GetTimeScale();

	// フェードインを始める
	if (MyLib::CheckFrameTriggered(m_frame, m_prevFrame, kFadeInStartTime))
	{
		FadeManager::GetInstance().StartFadeIn();
	}

	// アニメーションを始める
	if (MyLib::CheckFrameTriggered(m_frame, m_prevFrame, kAppearTime))
	{
		m_owner.GetComponent<Animator>()->Play(L"Mutant|AppearRoar");
	}

	// 頭の位置から咆哮エフェクトを出す
	if (MyLib::CheckFrameTriggered(m_frame, m_prevFrame, kRoarEffectTime))
	{
		EffectManager::GetInstance().PlayEffect(L"BossRoarEffect", GetFramePos(L"mixamorig:Head"));
	}

	// アニメーションが終わったら行動開始
	if (m_owner.GetComponent<Animator>()->IsEnd() && m_frame > kAppearTime)
	{
		EventManager::GetInstance().CallEvent(L"BossAppearEnd");
		m_owner.GetComponent<StateMachine<Mutant>>()->ChangeState(std::make_unique<MutantStateOrbit>(m_owner));
		return;
	}
}

void MutantStateAppear::Exit()
{
}