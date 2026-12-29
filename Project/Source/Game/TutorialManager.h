#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "Game/GameObjects/Character/Player/Player.h"

class TutorialUI;

/// <summary>
/// チュートリアルの進行を管理するクラス。
/// csvに書かれた手順を上から順番に進め、手順が始まるたびに操作を解禁して説明を表示する。
/// </summary>
class TutorialManager
{
public:
	TutorialManager();
	~TutorialManager();

	// 手順のcsvを読み込む
	void Load(const std::wstring& stepFilePath);

	// 最初の手順を始める(カメラ操作以外はできない状態になる)
	void Init(const std::shared_ptr<Player>& pPlayer);
	void Update();

private:
	// 手順の達成条件
	enum class Condition
	{
		Move,	// 移動する
		Camera,	// カメラを動かす
		Dash,	// ダッシュする
	};

	// 1つの手順
	struct Step
	{
		std::optional<Player::Ability> unlock;	// 始まったときに解禁する操作(ない場合もある)
		Condition condition = Condition::Move;	// 達成条件
		int count = 0;							// 条件を満たす必要があるフレーム数
		std::wstring button;					// 画面に出すボタンの名前(TutorialUIを参照)
		std::wstring text;						// 説明文
		std::wstring subText;					// 補足の説明文
	};

	void StartStep(int index);
	// 今のフレームで達成条件を満たしているか
	bool IsConditionMet(Condition condition) const;

private:
	std::weak_ptr<Player> m_pPlayer;
	std::shared_ptr<TutorialUI> m_pUI;

	std::vector<Step> m_steps;
	int m_stepIndex = 0;
	int m_count = 0;		// 達成条件を満たしたフレーム数
	int m_clearFrame = 0;	// 達成してから経ったフレーム数
};
