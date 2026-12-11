#pragma once
#include <memory>

class Player;
class GameObject;
class HackBoardRenderer;

class HackingManager
{
public:
	HackingManager();
	~HackingManager();

	void Init(const std::shared_ptr<Player>& pPlayer);
	void Update();
	void Draw();

	void SetTarget(std::shared_ptr<GameObject> pTarget) { m_pHackingObject = pTarget; }
	std::shared_ptr<GameObject> GetTarget() const { return m_pHackingObject.lock(); }

private:
	std::weak_ptr<Player> m_pPlayer;
	std::weak_ptr<GameObject> m_pHackingObject;
	// ハッキング盤面の描画(シェーダーのロードを1回で済ませるため、ここで1つだけ持つ)
	std::unique_ptr<HackBoardRenderer> m_pBoardRenderer;
};