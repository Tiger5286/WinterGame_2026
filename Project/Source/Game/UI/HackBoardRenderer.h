#pragma once
#include <vector>
#include "Components/Hackable.h"

// ハッキング盤面をシェーダーで描画するクラス
// HackingManagerが1つだけ持つ(敵ごとには持たない)
class HackBoardRenderer
{
public:
	HackBoardRenderer();
	~HackBoardRenderer();

	// シェーダー・定数バッファ・レンダーターゲットを作る
	void Init();
	// 盤面の変化を見てアニメーションの状態を更新する(ハッキング対象がいるときに毎フレーム呼ぶ)
	void Update(Hackable& hackable);
	// ハッキング対象がいなくなったときに呼ぶ(次の対象で起動演出からやり直す)
	void Reset();
	void Draw(const Hackable::BoardView& view);

private:
	// HackBoard.hlsl の BoardCB と並びを合わせる
	struct BoardCB
	{
		float rtSize[2];
		float boardOrigin[2];
		float boardCells[2];
		float cellPx;
		float time;
		float cursor[2];
		float pathCount;
		float timeRate;
		float gaugeOrigin[2];
		float gaugeSize[2];
		float moveTime;
		float hitRedTime;
		float goalTime;
		float hitRedCell;
		float cells[64][4];
		float path[64][4];
	};

	// HackPost.hlsl の PostCB と並びを合わせる
	struct PostCB
	{
		float time;
		float glitch;
		float flash;
		float boot;
		float uvMax[2];
		float rtSize[2];
	};

private:
	// 起動してからの実時間(秒)。タイムスケールの影響を受けない
	float GetTime() const;
	// シェーダーを使って四角形を描く
	void DrawQuad(float x, float y, float w, float h, float uMax, float vMax) const;
	// 盤面の大きさから1マスのサイズ(px)を求める
	int CalcCellPx(int cols, int rows) const;
	// 今いるマスの上下左右に、そちらへ動くボタン(ABXY)のアイコンを描く
	void DrawButtonGuide(const Hackable::BoardView& view, int cellPx, float now) const;

private:
	int m_boardPS = -1;
	int m_postPS = -1;
	int m_boardCB = -1;
	int m_postCB = -1;
	int m_screen = -1;
	int m_guideFont = -1;	// ボタンアイコンの文字用
	float m_uvMax[2] = { 1.0f, 1.0f };

	long long m_startCount = 0;

	// 今見ている対象(切り替わったら起動演出からやり直す)
	const Hackable* m_pTarget = nullptr;
	// 各マスが光り始めた時刻(-1で未通過)
	std::vector<float> m_visitTime;

	float m_bootTime = -100.0f;
	float m_moveTime = -100.0f;
	float m_hitRedTime = -100.0f;
	float m_goalTime = -100.0f;
	int m_hitRedCell = -1;
};
