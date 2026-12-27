#include "TitleDrone.h"
#include "DxLib.h"
#include <cmath>
#include "Resource/ResourceManager.h"
#include "Resource/Model.h"
#include "Components/Transform.h"
#include "Components/Animator/SimpleAnimator.h"

namespace
{
	const Vector3 kPos = { -548.0f, 188.0f, 2245.0f };
	const Vector3 kScale = Vector3::One() * 0.5f;

	constexpr const wchar_t* kAnimName = L"Scene";

	constexpr float kSwingHeight = 5.0f;	// 上下に揺れる幅
	constexpr int kSwingCycleFrame = 180;	// 1往復にかかるフレーム数
}

TitleDrone::TitleDrone()
{
}

TitleDrone::~TitleDrone()
{
}

void TitleDrone::Init()
{
	m_pModel = ResourceManager::GetInstance().DuplicateModel(L"MiniDrone");

	m_transform->scale = kScale;
	UpdatePos();

	m_animator = AddComponent<SimpleAnimator>();
	m_animator->Init(m_pModel.get());
	m_animator->Play(kAnimName);
}

void TitleDrone::Update()
{
	m_swingFrame = (m_swingFrame + 1) % kSwingCycleFrame;
	UpdatePos();

	// 本編のスロー演出の影響を受けないように、タイムスケールは使わない
	m_animator->Update(1.0f);
}

void TitleDrone::Draw()
{
	m_pModel->Draw();
}

void TitleDrone::UpdatePos()
{
	const float wave = std::sin(DX_TWO_PI_F * m_swingFrame / kSwingCycleFrame);
	m_transform->pos = kPos;
	m_transform->pos.y += wave * kSwingHeight;
	m_pModel->SetTransform(*m_transform);
}
