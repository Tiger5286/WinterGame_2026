#include "LoadDrone.h"
#include "DxLib.h"
#include <cmath>
#include "Resource/ResourceManager.h"
#include "Resource/Model.h"
#include "Components/Transform.h"
#include "Components/Animator/SimpleAnimator.h"

namespace
{
	const Vector3 kScale = Vector3::One() * 0.5f;

	constexpr const wchar_t* kAnimName = L"Scene";

	constexpr float kSwingHeight = 3.0f;	// 上下に揺れる幅
	constexpr int kSwingCycleFrame = 180;	// 1往復にかかるフレーム数

	constexpr float kStartRotY = 0.5f;		// 最初の向き(ラジアン)
	constexpr int kRotCycleFrame = 420;		// 1回転にかかるフレーム数
}

LoadDrone::LoadDrone()
{
}

LoadDrone::~LoadDrone()
{
}

void LoadDrone::Init()
{
	// ミニドローンは常にロードされているので、ロード中でも使える
	m_pModel = ResourceManager::GetInstance().DuplicateModel(L"MiniDrone");

	m_transform->scale = kScale;
	UpdateTransform();

	m_animator = AddComponent<SimpleAnimator>();
	m_animator->Init(m_pModel.get());
	m_animator->Play(kAnimName);
}

void LoadDrone::Update()
{
	m_swingFrame = (m_swingFrame + 1) % kSwingCycleFrame;
	m_rotFrame = (m_rotFrame + 1) % kRotCycleFrame;
	UpdateTransform();

	// 本編のスロー演出の影響を受けないように、タイムスケールは使わない
	m_animator->Update(1.0f);
}

void LoadDrone::Draw()
{
	m_pModel->Draw();
}

void LoadDrone::UpdateTransform()
{
	const float wave = std::sin(DX_TWO_PI_F * m_swingFrame / kSwingCycleFrame);
	m_transform->pos.y = wave * kSwingHeight;
	m_transform->rot.y = kStartRotY + DX_TWO_PI_F * m_rotFrame / kRotCycleFrame;
	m_pModel->SetTransform(*m_transform);
}
