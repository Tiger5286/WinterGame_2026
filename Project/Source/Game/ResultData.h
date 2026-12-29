#pragma once

/// <summary>
/// リザルト画面に渡す、1回のプレイの結果
/// </summary>
struct ResultData
{
	bool isClear = false;	// true:クリア / false:ゲームオーバー
	int stage = 1;			// 遊んだステージの番号(1から始まる)
	int playFrame = 0;		// プレイ時間(フレーム数)
	int defeatNum = 0;		// 倒した敵の数
	int damagedNum = 0;		// 攻撃を受けた回数
};
