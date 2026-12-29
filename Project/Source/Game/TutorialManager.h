#pragma once
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "Game/GameObjects/Character/Player/Player.h"

class Camera;
class TutorialUI;

/// <summary>
/// チュートリアルの進行を管理するクラス。
/// csvに書かれた手順を上から順番に進め、手順が始まるたびに操作を解禁して説明を表示する。
/// 手順はいくつかのパートに分かれていて、落下や死亡をしたらそのパートの最初からやり直す。
/// </summary>
class TutorialManager :
	public std::enable_shared_from_this<TutorialManager>
{
public:
	TutorialManager();
	~TutorialManager();

	// 手順とパートのcsvを読み込む
	void Load(const std::wstring& stepFilePath, const std::wstring& partFilePath);

	/// <summary>
	/// 指定したパートの最初の手順を始める。それより前のパートで教えた操作だけができる状態になる。
	/// </summary>
	void Init(const std::shared_ptr<Player>& pPlayer, const std::shared_ptr<Camera>& pCamera, int startPart);
	void Update();

	// すべて終わったときに呼ぶ。説明を消して「チュートリアル完了」を表示する
	void Complete();

	// 今のパートの番号
	int GetPart() const { return m_part; }

private:
	// 手順の達成条件
	enum class Condition
	{
		Move,	// 移動する
		Camera,	// カメラを動かす
		Dash,	// ダッシュする
		Aim,	// エイムする
		Event,	// 指定したイベントが起きる(countは起きる回数)
		Dodge,	// 敵の攻撃を回避でかわす
		Wait,	// 何もしなくても、時間が経つと次に進む(知らせるだけの手順)
	};

	// 1つの手順
	struct Step
	{
		int part = 0;							// どのパートの手順か
		std::optional<Player::Ability> unlock;	// 始まったときに解禁する操作(ない場合もある)
		Condition condition = Condition::Move;	// 達成条件
		int count = 0;							// 条件を満たす必要があるフレーム数(Eventのときは回数)
		std::wstring eventName;					// 条件がEventのときの、イベントの名前
		std::wstring button;					// 画面に出すボタンの名前(TutorialUIを参照)
		std::wstring text;						// 説明文
		std::wstring subText;					// 補足の説明文
	};

	// パートの開始位置と向き
	struct Part
	{
		Vector3 pos;
		float angle = 0.0f;
	};

	void LoadStep(const std::wstring& filePath);
	void LoadPart(const std::wstring& filePath);

	// 敵の攻撃を回避でかわしたかを調べるための関数
	void OnEnemyAttackStart();
	void UpdateDodgeCheck();
	void OnEnemyAttackEnd();

	void StartStep(int index);
	// 今のパートの開始位置に戻す
	void ReturnToPartStart();
	// 今のフレームで達成条件を満たしているか
	bool IsConditionMet(const Step& step) const;

private:
	std::weak_ptr<Player> m_pPlayer;
	std::weak_ptr<Camera> m_pCamera;
	std::shared_ptr<TutorialUI> m_pUI;

	std::vector<Step> m_steps;
	std::unordered_map<int, Part> m_parts;			// パートの番号と開始位置
	std::unordered_map<std::wstring, int> m_eventCounts;	// 条件になっているイベントの名前と、起きた回数
	int m_stepIndex = 0;
	int m_part = 0;			// 今のパートの番号
	int m_count = 0;		// 達成条件を満たしたフレーム数
	int m_clearFrame = 0;	// 達成してから経ったフレーム数
	bool m_isCompleted = false;	// 完了の表示に切り替わったか

	bool m_isEnemyAttacking = false;	// 敵の攻撃が始まってから、当たらなくなるまでtrue
	bool m_isDodged = false;			// 今の攻撃の間に回避を使ったか
	int m_startDamagedNum = 0;			// 今の攻撃が始まったときの、攻撃を受けた回数
	bool m_isDodgeSuccess = false;		// 攻撃を回避でかわしたことがあるか
};
