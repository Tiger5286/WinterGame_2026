#include "Hackable.h"
#include "Game.h"
#include "DxLib.h"
#include "System/PadInput.h"
#include <algorithm>
#include "Utility/MyLib.h"
#include <cassert>
#include <string>
#include "System/Time.h"
#include <map>
#include <cmath>
#include "Resource/ResourceManager.h"
#include "Resource/Graph.h"

namespace
{
	// 最大ハッキング時間
	constexpr int kMaxHackingFrame = 60 * 20;
	
	constexpr int kMinHackFrame = 60 * 3;

	// 最大ダメージ
	constexpr int kMaxDamage = 100;
	// 最低ダメージ
	constexpr int kMinDamage = 20;
}

Hackable::Hackable()
{
}

Hackable::~Hackable()
{
}

void Hackable::Init()
{
	const BoardData& data = m_boardData;

	// 盤面をすべて何もないマスで作り直す
	m_board.resize(m_boardData.size.y);
	for (auto& line : m_board)
	{
		line.resize(m_boardData.size.x);
		for (auto& cell : line)
		{
			cell = {};
		}
	}
	// ゴール位置を設定
	m_board[data.goalPos.y][data.goalPos.x].type = NodeType::Goal;

	// 開始位置に戻す
	m_pos.resize(1);
	m_pos.back() = data.startPos;

	// ランダムにノードを配置する関数　引数(候補の座標、配置するノードの数、配置するノードの種類)
	std::function placeRandom = [this](std::vector<Vector2Int> candidates, int num, NodeType type)
	{
		// 候補の配列をランダムに入れ替える(Fisher-Yatesシャッフル)
		for (int i = candidates.size() - 1; i > 0; i--)
		{
			int j = GetRand(i);
			std::swap(candidates[i], candidates[j]);
		}
		// 配置する数分、ランダムにした配列の順番にノードを置いていく
		for (int i = 0; i < num; i++)
		{
			m_board[candidates[i].y][candidates[i].x].type = type;
		}
	};

	// 特殊ノードをランダムに配置する関数
	std::function placeRandomSpecial = [this](std::vector<Vector2Int> candidates, std::vector<SpecialNodes::Type> special)
		{
			if (candidates.size() < special.size())
			{
				assert(false && "Hackable::Init() : 盤面の空きマスの数以上の数の特殊ノードを配置しようとしています");
				return;
			}
			// 候補の配列をランダムに入れ替える(Fisher-Yatesシャッフル)
			for (int i = candidates.size() - 1; i > 0; i--)
			{
				int j = GetRand(i);
				std::swap(candidates[i], candidates[j]);
			}
			// 特殊ノードを置いていく
			for (int i = 0; i < special.size(); i++)
			{
				m_board[candidates[i].y][candidates[i].x].type = NodeType::Special;
				m_board[candidates[i].y][candidates[i].x].special = special[i];
			}
		};

	// 赤マスは候補(r)の中から選ぶ
	placeRandom(data.redCandidates, data.redNum, NodeType::Red);

	// 青マスは開始位置・ゴール・赤マスの候補以外の普通のマス(.)から選ぶ
	std::vector<Vector2Int> blueCandidates;
	for (int y = 0; y < data.size.y; y++)
	{
		for (int x = 0; x < data.size.x; x++)
		{
			// 調べる位置
			const Vector2Int pos(x, y);
			// スタート、ゴール位置なら飛ばす
			if (pos == data.startPos || pos == data.goalPos) continue;
			// 赤マスが出る可能性のある位置なら飛ばす
			if (std::find(data.redCandidates.begin(), data.redCandidates.end(), pos) != data.redCandidates.end()) continue;
			// 青マスの候補の配列に追加する
			blueCandidates.push_back(pos);
		}
	}
	// 青マスを配置する
	placeRandom(blueCandidates, data.blueNum, NodeType::Open);

	// 特殊ノードを置くマスを選ぶ
	std::vector<Vector2Int> specialCandidates;
	for (int y = 0; y < data.size.y; y++)
	{
		for (int x = 0; x < data.size.x; x++)
		{
			// 調べる位置
			const Vector2Int pos(x, y);
			// スタート位置なら飛ばす
			if (pos == data.startPos) continue;
			if (m_board[y][x].type == NodeType::None)
			{
				specialCandidates.push_back(pos);
			}
		}
	}
	// 配置する
	placeRandomSpecial(specialCandidates, m_specialNodes);
}

void Hackable::Update(float timeScale)
{
	m_hackFrame -= timeScale;
	m_hackFrame = (std::max)(m_hackFrame, 0.0f);
}

std::optional<Hackable::HackedData> Hackable::UpdateHacking()
{
	// 移動前後の経路の長さで、進んだか戻ったかを判定する(描画の演出用)
	const size_t prevPathNum = m_pos.size();
	Move();
	if (m_pos.size() > prevPathNum) m_event = BoardEvent::Move;
	else if (m_pos.size() < prevPathNum) m_event = BoardEvent::Back;

	// 赤マスを踏んだら開始位置からやり直し
	const Vector2Int& nowPos = m_pos.back();
	if (m_board[nowPos.y][nowPos.x].type == NodeType::Red)
	{
		m_hitRedPos = nowPos;
		m_pos.resize(1);
		m_pos.back() = m_boardData.startPos;
		m_event = BoardEvent::HitRed;
		return std::nullopt;
	}
	// ゴール時の処理
	if (m_pos.back() == m_boardData.goalPos)
	{
		HackedData data = {};

		// いくつ青マスを通ったか求める
		int openNum = 0;
		// 通った特殊ノードを求める
		std::vector<SpecialNodes::Type> specials;
		for (const auto& pos : m_pos)
		{
			const auto& nodeData = m_board[pos.y][pos.x];
			if (nodeData.type == NodeType::Open)
			{
				openNum++;
			}
			else if (nodeData.type == NodeType::Special)
			{
				specials.push_back(nodeData.special);
			}
		}
		// ダメージを計算
		int damage = (kMaxDamage - kMinDamage) / m_boardData.blueNum;
		damage *= openNum;
		damage += kMinDamage;
		data.damage = damage;
		// 求めた特殊ノードを入れる
		data.specials = specials;

		// ハッキング発動
		Time::GetInstance().SetTimeScaleSmooth(0.25f, 1.0f, 0.1f, 30);
		m_info.func(data);

		// ハッキングが持続する時間を求める
		if (openNum > 0)
		{
			m_hackFrame += kMaxHackingFrame / m_boardData.blueNum * openNum;
		}
		else
		{
			m_hackFrame += kMinHackFrame;
		}
		m_hackFrame = std::clamp(m_hackFrame, 0.0f, static_cast<float>(kMaxHackingFrame));
		// 盤面を初期状態に戻す
		Init();
		m_event = BoardEvent::Goal;
		return data;
	}
	return std::nullopt;
}

Hackable::BoardView Hackable::MakeView() const
{
	BoardView view;
	view.board = &m_board;
	view.path = &m_pos;
	view.start = m_boardData.startPos;
	view.goal = m_boardData.goalPos;
	view.hitRedPos = m_hitRedPos;
	view.timeRate = m_hackFrame / kMaxHackingFrame;
	return view;
}

Hackable::BoardEvent Hackable::PopEvent()
{
	BoardEvent event = m_event;
	m_event = BoardEvent::None;
	return event;
}

bool Hackable::LoadData(const std::wstring& filePath)
{
	auto boardData = MyLib::LoadCSV(filePath);

	// 青マスの数を取得
	if (boardData[0][0] == L"blueNum")
	{
		m_boardData.blueNum = std::stoi(boardData[0][1]);
	}
	else
	{
		assert(false && "1行目がblueNumではありませんでした");
		return false;
	}
	// 赤マスの数を取得
	if (boardData[1][0] == L"redNum")
	{
		m_boardData.redNum = std::stoi(boardData[1][1]);
	}
	else
	{
		assert(false && "2行目がredNumではありませんでした");
		return false;
	}
	// ボードをfor文で見る
	int x = 0; int y = 0;
	for (y = 0; y < boardData.size() - 2; y++)
	{
		for (x = 0; x < boardData[2].size(); x++)
		{
			std::wstring node = boardData[y + 2][x];
			if (node == L".")
			{
				// 何もしない
			}
			else if (node == L"S")
			{
				m_boardData.startPos = { x, y };
			}
			else if (node == L"G")
			{
				m_boardData.goalPos = { x,y };
			}
			else if (node == L"r")
			{
				m_boardData.redCandidates.push_back(Vector2Int(x, y));
			}
			else
			{
				assert(false && "ボードの中に不明な記号があります");
				return false;
			}
		}
	}
	m_boardData.size.x = x;
	m_boardData.size.y = y;

	return true;
}

void Hackable::SetSpecialNodes(const std::vector<SpecialNodes::Type>& specialNodes, int version)
{
	// バージョンが同じなら何もしない
	if (m_version == version) return;
	// バージョンが違ったら特殊ノードの一覧を更新して初期化
	m_specialNodes = specialNodes;
	m_version = version;
	Init();
}

void Hackable::Move()
{
	auto& input = PadInput::GetInstance();

	if (input.IsTriggerd(XINPUT_BUTTON_A))
	{
		Vector2Int nextPos = m_pos.back();
		nextPos.y++;

		if (m_pos.size() > 1 && nextPos == m_pos[m_pos.size() - 2])
		{	// 移動先がひとつ前のマスなら戻る
			m_pos.pop_back();
		}
		else if (nextPos.y < m_board.size())
		{
			// 移動先をもう通ったかどうか確認
			bool isPassed = false;
			for (const auto& pos : m_pos)
			{
				if (nextPos == pos)
				{
					isPassed = true;
				}
			}
			// 通ってないなら移動
			if (!isPassed)
			{
				// 移動先がボードの範囲内なら移動
				m_pos.push_back(nextPos);
			}
		}
	}
	if (input.IsTriggerd(XINPUT_BUTTON_B))
	{
		Vector2Int nextPos = m_pos.back();
		nextPos.x++;

		if (m_pos.size() > 1 && nextPos == m_pos[m_pos.size() - 2])
		{	// 移動先がひとつ前のマスなら戻る
			m_pos.pop_back();
		}
		else if (nextPos.x < m_board[m_pos.back().y].size())
		{
			// 移動先をもう通ったかどうか確認
			bool isPassed = false;
			for (const auto& pos : m_pos)
			{
				if (nextPos == pos)
				{
					isPassed = true;
				}
			}
			// 通ってないなら移動
			if (!isPassed)
			{
				// 移動先がボードの範囲内なら移動
				m_pos.push_back(nextPos);
			}
		}
	}
	if (input.IsTriggerd(XINPUT_BUTTON_X))
	{
		Vector2Int nextPos = m_pos.back();
		nextPos.x--;

		if (m_pos.size() > 1 && nextPos == m_pos[m_pos.size() - 2])
		{	// 移動先がひとつ前のマスなら戻る
			m_pos.pop_back();
		}
		else if (nextPos.x >= 0)
		{
			// 移動先をもう通ったかどうか確認
			bool isPassed = false;
			for (const auto& pos : m_pos)
			{
				if (nextPos == pos)
				{
					isPassed = true;
				}
			}
			// 通ってないなら移動
			if (!isPassed)
			{
				// 移動先がボードの範囲内なら移動
				m_pos.push_back(nextPos);
			}
		}
	}
	if (input.IsTriggerd(XINPUT_BUTTON_Y))
	{
		Vector2Int nextPos = m_pos.back();
		nextPos.y--;

		if (m_pos.size() > 1 && nextPos == m_pos[m_pos.size() - 2])
		{	// 移動先がひとつ前のマスなら戻る
			m_pos.pop_back();
		}
		else if (nextPos.y >= 0)
		{
			// 移動先をもう通ったかどうか確認
			bool isPassed = false;
			for (const auto& pos : m_pos)
			{
				if (nextPos == pos)
				{
					isPassed = true;
				}
			}
			// 通ってないなら移動
			if (!isPassed)
			{
				// 移動先がボードの範囲内なら移動
				m_pos.push_back(nextPos);
			}
		}
	}
}
