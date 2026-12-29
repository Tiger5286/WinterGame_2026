#include "EnemyBase.h"
#include "Game/GameObjectManager.h"
#include "Game/GameObjects/SpecialNodeItem.h"
#include "Components/Transform.h"
#include "System/UIManager.h"
#include "System/EventManager.h"

namespace
{
	// 弱点を撃たれた時のダメージ倍率
	constexpr float kWeakPointDamageRate = 1.5f;
	// ハッキングされてないときのダメージ減衰率
	constexpr float kNotHackedDamageRate = 0.1f;
	// クリティカルノード発動時のダメージ倍率
	constexpr float kCriticalNodeRate = 3.0f;

	// 死んだとき特殊ノードを落とす確率(%)
	constexpr int kDropSpecialNodeProbability = 40;
}

EnemyBase::EnemyBase(const SpawnContext::Info& info) :
	m_pPlayer(info.pPlayer),
	m_pGameObjectManager(info.pGameObjectManager),
	m_canDropSpecialNode(info.canDropSpecialNode)
{
	m_tag = GameObject::Tag::Enemy;
}

EnemyBase::~EnemyBase()
{
}

void EnemyBase::OnDamage(int damage, const Vector3& hitPos, DamageNumberUI::Type type)
{
	// 死亡中はダメージを受けない
	if (IsDying()) return;

	// 敵が消えても数値が残るように、UIManagerに所有させる
	UIManager::GetInstance().AddTemporaryUI(std::make_shared<DamageNumberUI>(damage, hitPos, type));

	m_hp -= damage;

	if (m_hp <= 0)
	{
		m_hp = 0;
		Death();
		// 倒された数を数えてもらうために知らせる
		EventManager::GetInstance().CallEvent(L"EnemyDefeated");
	}
}

void EnemyBase::OnHacked(Hackable::HackedData data)
{
	int damage = data.damage;
	auto type = DamageNumberUI::Type::Hack;
	for (const auto& special : data.specials)
	{
		if (special == SpecialNodes::Type::Critical)
		{
			damage *= kCriticalNodeRate;
			type = DamageNumberUI::Type::Critical;
			break;
		}
	}

	// ハッキング対象の位置に数値を出す
	const Vector3 hitPos = GetComponent<Transform>()->pos + GetComponent<Hackable>()->GetHackLocalPos();
	OnDamage(damage, hitPos, type);
}

void EnemyBase::OnWasShot(const CollisionManager::ShotInfo& info)
{
	// 死亡中は撃たれても何もしない(死亡ステートに入り直さない)
	if (IsDying()) return;

	int damage = 0;
	auto type = DamageNumberUI::Type::Normal;
	if (GetComponent<Hackable>()->IsHacked())
	{
		if (info.isWeakPoint)
		{
			damage = info.damage * kWeakPointDamageRate;
			type = DamageNumberUI::Type::WeakPoint;
		}
		else
		{
			damage = info.damage;
		}
	}
	else
	{
		damage = info.damage * kNotHackedDamageRate;
		type = DamageNumberUI::Type::NotHacked;
	}

	EventManager::GetInstance().CallEvent(L"EnemyShot");
	OnDamage(damage, info.hitPos, type);
}

void EnemyBase::DropSpecialNode()
{
	if (!m_canDropSpecialNode) return;

	auto goManager = m_pGameObjectManager.lock();
	if (!goManager) return;

	int rand = GetRand(99);
	if (rand < kDropSpecialNodeProbability)
	{
		Vector3 pos = GetComponent<Transform>()->pos;
		goManager->Add(std::make_shared<SpecialNodeItem>(pos, SpecialNodes::GetSpecialNodeTypeRandom(), m_pPlayer.lock()));
	}
}
