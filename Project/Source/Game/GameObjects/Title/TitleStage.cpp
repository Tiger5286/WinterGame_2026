#include "TitleStage.h"
#include "Resource/ResourceManager.h"
#include "Resource/Model.h"

TitleStage::TitleStage(const std::wstring& modelKey) :
	m_modelKey(modelKey)
{
}

TitleStage::~TitleStage()
{
}

void TitleStage::Init()
{
	m_pModel = ResourceManager::GetInstance().DuplicateModel(m_modelKey);
}

void TitleStage::Update()
{
}

void TitleStage::Draw()
{
	m_pModel->Draw();
}
