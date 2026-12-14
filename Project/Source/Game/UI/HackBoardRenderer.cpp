#include "HackBoardRenderer.h"
#include "DxLib.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include "Resource/ResourceManager.h"
#include "Resource/Graph.h"
#include "Game/SpecialNodes.h"

namespace
{
	// シェーダーのファイル
	constexpr const wchar_t* kBoardShaderPath = L"data/shaders/HackBoard.pso";
	constexpr const wchar_t* kPostShaderPath = L"data/shaders/HackPost.pso";

	// 盤面を描く範囲(画面上の左上と大きさ)
	constexpr int kBoardLeft = 800;
	constexpr int kBoardTop = 200;
	constexpr int kBoardAreaSize = 350;

	// レンダーターゲットの余白(左側はゲージを置くので広い)
	constexpr int kMarginLeft = 70;
	constexpr int kMargin = 20;
	constexpr int kScreenW = kMarginLeft + kBoardAreaSize + kMargin;
	constexpr int kScreenH = kMargin + kBoardAreaSize + kMargin;

	// 残り時間ゲージ(レンダーターゲット上の位置)
	constexpr float kGaugeLeft = 24.0f;
	constexpr float kGaugeWidth = 32.0f;

	// シェーダーに渡せるマスの最大数(HLSL側の配列の大きさと同じ)
	constexpr int kMaxCells = 64;

	// 定数バッファを入れるスロット(HLSLの register(b4))
	constexpr int kConstantBufferSlot = 4;

	// 演出の長さ(秒)
	constexpr float kGlitchSec = 0.4f;
	constexpr float kFlashSec = 0.3f;
	constexpr float kBootSec = 0.25f;

	// 特殊ノードのアイコンの大きさ(マスに対する割合)
	constexpr float kIconRate = 0.55f;

	// まだ起きていない演出の時刻(十分昔にしておく)
	constexpr float kNoTime = -100.0f;

	// ボタンアイコンの情報(ボタンと動く方向の対応は Hackable::Move と合わせること)
	struct ButtonGuide
	{
		const wchar_t* label;
		int dx;
		int dy;
		unsigned int color;
	};
	constexpr ButtonGuide kButtonGuides[] = {
		{ L"A",  0,  1, 0x5cd65c },	// 下
		{ L"B",  1,  0, 0xff5050 },	// 右
		{ L"X", -1,  0, 0x4a9dff },	// 左
		{ L"Y",  0, -1, 0xffc832 },	// 上
	};
	// アイコンの半径(マスに対する割合)
	constexpr float kGuideRadiusRate = 0.19f;
	// アイコンの文字
	constexpr const wchar_t* kGuideFontName = L"源ノ角ゴシック JP Medium";
	constexpr int kGuideFontSize = 24;
	// 1つ前のマスへ戻るボタンは薄く出す
	constexpr int kGuideBackAlpha = 110;
	// 動いた直後にアイコンが膨らむ演出の長さ(秒)
	constexpr float kGuidePopSec = 0.2f;

	// 0～1で、1から0へ減っていく演出の強さを求める
	float Decay(float now, float startTime, float duration)
	{
		const float rate = 1.0f - (now - startTime) / duration;
		const float clamped = std::clamp(rate, 0.0f, 1.0f);
		return clamped * clamped;
	}
}

HackBoardRenderer::HackBoardRenderer()
{
}

HackBoardRenderer::~HackBoardRenderer()
{
	if (m_boardPS != -1) DeleteShader(m_boardPS);
	if (m_postPS != -1) DeleteShader(m_postPS);
	if (m_boardCB != -1) DeleteShaderConstantBuffer(m_boardCB);
	if (m_postCB != -1) DeleteShaderConstantBuffer(m_postCB);
	if (m_screen != -1) DeleteGraph(m_screen);
	if (m_guideFont != -1) DeleteFontToHandle(m_guideFont);
}

void HackBoardRenderer::Init()
{
	// 定数バッファは16バイト単位でないといけない
	static_assert(sizeof(BoardCB) % 16 == 0, "BoardCBのサイズが16の倍数になっていません");
	static_assert(sizeof(PostCB) % 16 == 0, "PostCBのサイズが16の倍数になっていません");

	m_boardPS = LoadPixelShader(kBoardShaderPath);
	assert(m_boardPS != -1 && "HackBoardRenderer::Init() : HackBoard.pso が読み込めませんでした");
	m_postPS = LoadPixelShader(kPostShaderPath);
	assert(m_postPS != -1 && "HackBoardRenderer::Init() : HackPost.pso が読み込めませんでした");

	m_boardCB = CreateShaderConstantBuffer(sizeof(BoardCB));
	m_postCB = CreateShaderConstantBuffer(sizeof(PostCB));

	// 盤面を描くレンダーターゲット(透明部分があるのでアルファ付き)
	m_screen = MakeScreen(kScreenW, kScreenH, TRUE);
	// テクスチャが2のべき乗サイズで作られることがあるので、実際に使うUVの範囲を求めておく
	int texW = kScreenW;
	int texH = kScreenH;
	GetGraphTextureSize(m_screen, &texW, &texH);
	m_uvMax[0] = static_cast<float>(kScreenW) / texW;
	m_uvMax[1] = static_cast<float>(kScreenH) / texH;

	m_guideFont = CreateFontToHandle(kGuideFontName, kGuideFontSize, 7, DX_FONTTYPE_ANTIALIASING_8X8);

	m_startCount = GetNowHiPerformanceCount();
	m_visitTime.assign(kMaxCells, -1.0f);
}

void HackBoardRenderer::Update(Hackable& hackable)
{
	const float now = GetTime();
	const Hackable::BoardView view = hackable.MakeView();
	const auto& board = *view.board;
	const auto& path = *view.path;
	const int cols = static_cast<int>(board[0].size());

	// ハッキング対象が変わったら起動演出からやり直す
	const bool isNewTarget = (m_pTarget != &hackable);
	if (isNewTarget)
	{
		m_pTarget = &hackable;
		m_bootTime = now;
		m_moveTime = kNoTime;
		m_hitRedTime = kNoTime;
		m_goalTime = kNoTime;
		m_hitRedCell = -1;
		std::fill(m_visitTime.begin(), m_visitTime.end(), -1.0f);
	}

	// 盤面で起きた出来事に合わせて演出の開始時刻を記録する
	switch (hackable.PopEvent())
	{
	case Hackable::BoardEvent::Move:
	case Hackable::BoardEvent::Back:
		m_moveTime = now;
		break;
	case Hackable::BoardEvent::HitRed:
		m_moveTime = now;
		m_hitRedTime = now;
		m_hitRedCell = view.hitRedPos.y * cols + view.hitRedPos.x;
		break;
	case Hackable::BoardEvent::Goal:
		m_goalTime = now;
		break;
	default:
		break;
	}

	// 経路に入ったマスには光り始めた時刻を入れ、外れたマスは-1に戻す
	std::vector<bool> isOnPath(kMaxCells, false);
	for (const auto& pos : path)
	{
		const int index = pos.y * cols + pos.x;
		if (index < kMaxCells) isOnPath[index] = true;
	}
	for (int i = 0; i < kMaxCells; i++)
	{
		if (!isOnPath[i])
		{
			m_visitTime[i] = -1.0f;
		}
		else if (m_visitTime[i] < 0.0f)
		{
			// 対象を切り替えた直後は、すでに通っていたマスをフラッシュさせずに光らせる
			m_visitTime[i] = isNewTarget ? now - 1.0f : now;
		}
	}
}

void HackBoardRenderer::Reset()
{
	m_pTarget = nullptr;
}

void HackBoardRenderer::Draw(const Hackable::BoardView& view)
{
	const float now = GetTime();
	const auto& board = *view.board;
	const auto& path = *view.path;
	const int rows = static_cast<int>(board.size());
	const int cols = static_cast<int>(board[0].size());
	assert(rows * cols <= kMaxCells && "HackBoardRenderer::Draw() : 盤面のマスが多すぎます(最大64マス)");
	const int cellPx = CalcCellPx(cols, rows);

	// ---------- 盤面シェーダーの定数バッファ ----------
	auto& boardCB = *static_cast<BoardCB*>(GetBufferShaderConstantBuffer(m_boardCB));
	boardCB.rtSize[0] = static_cast<float>(kScreenW);
	boardCB.rtSize[1] = static_cast<float>(kScreenH);
	boardCB.boardOrigin[0] = static_cast<float>(kMarginLeft);
	boardCB.boardOrigin[1] = static_cast<float>(kMargin);
	boardCB.boardCells[0] = static_cast<float>(cols);
	boardCB.boardCells[1] = static_cast<float>(rows);
	boardCB.cellPx = static_cast<float>(cellPx);
	boardCB.time = now;
	boardCB.cursor[0] = static_cast<float>(path.back().x);
	boardCB.cursor[1] = static_cast<float>(path.back().y);
	boardCB.pathCount = static_cast<float>((std::min)(static_cast<int>(path.size()), kMaxCells));
	boardCB.timeRate = view.timeRate;
	boardCB.gaugeOrigin[0] = kGaugeLeft;
	boardCB.gaugeOrigin[1] = static_cast<float>(kMargin);
	boardCB.gaugeSize[0] = kGaugeWidth;
	boardCB.gaugeSize[1] = static_cast<float>(cellPx * rows);
	boardCB.moveTime = m_moveTime;
	boardCB.hitRedTime = m_hitRedTime;
	boardCB.goalTime = m_goalTime;
	boardCB.hitRedCell = static_cast<float>(m_hitRedCell);
	for (int y = 0; y < rows; y++)
	{
		for (int x = 0; x < cols; x++)
		{
			const int index = y * cols + x;
			if (index >= kMaxCells) continue;
			const auto& node = board[y][x];
			boardCB.cells[index][0] = static_cast<float>(node.type);
			boardCB.cells[index][1] = m_visitTime[index];
			boardCB.cells[index][2] = static_cast<float>(node.special);
			boardCB.cells[index][3] = 0.0f;
		}
	}
	for (int i = 0; i < static_cast<int>(boardCB.pathCount); i++)
	{
		boardCB.path[i][0] = static_cast<float>(path[i].x);
		boardCB.path[i][1] = static_cast<float>(path[i].y);
		boardCB.path[i][2] = 0.0f;
		boardCB.path[i][3] = 0.0f;
	}
	UpdateShaderConstantBuffer(m_boardCB);

	// ---------- ポストエフェクトの定数バッファ ----------
	const float boot = std::clamp((now - m_bootTime) / kBootSec, 0.0f, 1.0f);
	auto& postCB = *static_cast<PostCB*>(GetBufferShaderConstantBuffer(m_postCB));
	postCB.time = now;
	postCB.glitch = Decay(now, m_hitRedTime, kGlitchSec);
	postCB.flash = Decay(now, m_goalTime, kFlashSec);
	postCB.boot = boot;
	postCB.uvMax[0] = m_uvMax[0];
	postCB.uvMax[1] = m_uvMax[1];
	postCB.rtSize[0] = static_cast<float>(kScreenW);
	postCB.rtSize[1] = static_cast<float>(kScreenH);
	UpdateShaderConstantBuffer(m_postCB);

	// ---------- レンダーターゲットに盤面を描く ----------
	// 描画先を切り替えてもカメラの設定が消えないようにする(この後に3Dの描画があっても壊さないため)
	const int prevScreen = GetDrawScreen();
	SetUseSetDrawScreenSettingReset(FALSE);
	SetDrawScreen(m_screen);
	ClearDrawScreen();

	// シェーダーの出力(アルファ込み)をそのまま書き込む
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetUsePixelShader(m_boardPS);
	SetUseTextureToShader(0, -1);
	SetShaderConstantBuffer(m_boardCB, DX_SHADERTYPE_PIXEL, kConstantBufferSlot);
	DrawQuad(0.0f, 0.0f, static_cast<float>(kScreenW), static_cast<float>(kScreenH), 1.0f, 1.0f);

	// 描画先を元に戻す
	SetDrawScreen(prevScreen);
	SetUseSetDrawScreenSettingReset(TRUE);

	// ---------- ポストエフェクトをかけて画面に描く ----------
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	SetUsePixelShader(m_postPS);
	SetUseTextureToShader(0, m_screen);
	SetShaderConstantBuffer(m_postCB, DX_SHADERTYPE_PIXEL, kConstantBufferSlot);
	DrawQuad(static_cast<float>(kBoardLeft - kMarginLeft), static_cast<float>(kBoardTop - kMargin),
		static_cast<float>(kScreenW), static_cast<float>(kScreenH), m_uvMax[0], m_uvMax[1]);
	SetUseTextureToShader(0, -1);
	SetUsePixelShader(-1);

	// ---------- 特殊ノードのアイコン(起動演出が終わってから出す) ----------
	if (boot >= 1.0f)
	{
		const float iconHalf = cellPx * kIconRate * 0.5f;
		for (int y = 0; y < rows; y++)
		{
			for (int x = 0; x < cols; x++)
			{
				const auto& node = board[y][x];
				if (node.type != Hackable::NodeType::Special) continue;

				const auto& info = SpecialNodes::kInfos.at(node.special);
				Graph* pGraph = ResourceManager::GetInstance().GetGraph(info.graphKey);
				if (!pGraph) continue;

				const float centerX = kBoardLeft + (x + 0.5f) * cellPx;
				const float centerY = kBoardTop + (y + 0.5f) * cellPx;
				DrawExtendGraphF(centerX - iconHalf, centerY - iconHalf, centerX + iconHalf, centerY + iconHalf,
					pGraph->GetHandle(), true);
			}
		}

		// ---------- 動かせる方向のボタンアイコン ----------
		DrawButtonGuide(view, cellPx, now);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void HackBoardRenderer::DrawButtonGuide(const Hackable::BoardView& view, int cellPx, float now) const
{
	const auto& board = *view.board;
	const auto& path = *view.path;
	const Vector2Int& nowPos = path.back();
	const int rows = static_cast<int>(board.size());
	const int cols = static_cast<int>(board[0].size());

	// 今いるマスの中心(画面座標)
	const float centerX = kBoardLeft + (nowPos.x + 0.5f) * cellPx;
	const float centerY = kBoardTop + (nowPos.y + 0.5f) * cellPx;
	// 動いた直後は小さい状態から膨らむ
	const float pop = 1.0f - 0.4f * Decay(now, m_moveTime, kGuidePopSec);
	const float radius = cellPx * kGuideRadiusRate * pop;
	// ゆっくり外側へ揺れて「こっちへ動ける」ことを伝える
	const float offset = cellPx * 0.5f + 2.0f + 2.0f * std::sin(now * 4.0f);
	const int fontSize = GetFontSizeToHandle(m_guideFont);

	for (const auto& guide : kButtonGuides)
	{
		const Vector2Int next(nowPos.x + guide.dx, nowPos.y + guide.dy);
		// 盤面の外には動けない
		if (next.x < 0 || next.y < 0 || next.x >= cols || next.y >= rows) continue;
		// 1つ前のマスなら戻るボタンなので薄く出す。それ以外の通ったマスへは動けない
		const bool isBack = path.size() > 1 && next == path[path.size() - 2];
		const bool isPassed = std::find(path.begin(), path.end(), next) != path.end();
		if (isPassed && !isBack) continue;

		// アイコンはマスの辺の真ん中(隣のマスとの境目)に置く
		const float x = centerX + guide.dx * offset;
		const float y = centerY + guide.dy * offset;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, isBack ? kGuideBackAlpha : 255);
		DrawCircleAA(x, y, radius + 3.0f, 32, 0x000000, true);	// 盤面の上でも見えるように外側を暗くする
		DrawCircleAA(x, y, radius, 32, 0x0a1420, true);
		DrawCircleAA(x, y, radius, 32, guide.color, false, 2.5f);

		const int width = GetDrawStringWidthToHandle(guide.label, 1, m_guideFont);
		DrawStringFToHandle(x - width * 0.5f, y - fontSize * 0.5f - 1.0f, guide.label, guide.color, m_guideFont);
	}
}

float HackBoardRenderer::GetTime() const
{
	// GetNowHiPerformanceCountはマイクロ秒単位
	return static_cast<float>(GetNowHiPerformanceCount() - m_startCount) / 1000000.0f;
}

void HackBoardRenderer::DrawQuad(float x, float y, float w, float h, float uMax, float vMax) const
{
	// 左上・右上・左下・右下の順(TRIANGLESTRIPで四角形になる)
	const float posX[4] = { x, x + w, x, x + w };
	const float posY[4] = { y, y, y + h, y + h };
	const float u[4] = { 0.0f, uMax, 0.0f, uMax };
	const float v[4] = { 0.0f, 0.0f, vMax, vMax };

	VERTEX2DSHADER vertex[4];
	for (int i = 0; i < 4; i++)
	{
		vertex[i].pos = VGet(posX[i], posY[i], 0.0f);
		vertex[i].rhw = 1.0f;
		vertex[i].dif = GetColorU8(255, 255, 255, 255);
		vertex[i].spc = GetColorU8(0, 0, 0, 0);
		vertex[i].u = u[i];
		vertex[i].v = v[i];
		vertex[i].su = 0.0f;
		vertex[i].sv = 0.0f;
	}
	DrawPrimitive2DToShader(vertex, 4, DX_PRIMTYPE_TRIANGLESTRIP);
}

int HackBoardRenderer::CalcCellPx(int cols, int rows) const
{
	return (std::min)(kBoardAreaSize / rows, kBoardAreaSize / cols);
}
