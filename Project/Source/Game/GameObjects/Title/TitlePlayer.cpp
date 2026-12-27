#include "TitlePlayer.h"
#include "Resource/ResourceManager.h"
#include "Resource/Model.h"
#include "Components/Transform.h"
#include "Components/Animator/SimpleAnimator.h"

namespace
{
	// すぐ後ろの壁にもたれかかる位置
	const Vector3 kPos = { -600.0f, 100.0f, 2278.0f };

	constexpr const wchar_t* kAnimName = L"Player|Sitting";
}

TitlePlayer::TitlePlayer()
{
}

TitlePlayer::~TitlePlayer()
{
}

void TitlePlayer::Init()
{
	m_pModel = ResourceManager::GetInstance().DuplicateModel(L"PlayerModel");

	m_transform->pos = kPos;
	m_pModel->SetTransform(*m_transform);

	m_animator = AddComponent<SimpleAnimator>();
	m_animator->Init(m_pModel.get());
	m_animator->Play(kAnimName);
}

void TitlePlayer::Update()
{
	// 本編のスロー演出の影響を受けないように、タイムスケールは使わない
	m_animator->Update(1.0f);
}

void TitlePlayer::Draw()
{
	m_pModel->Draw();
}
