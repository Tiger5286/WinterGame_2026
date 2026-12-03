#pragma once
#include "Vector3.h"
#include <vector>
#include <string>

namespace MyLib
{
	/// <summary>
	/// 二つの角度の最短の差を求める
	/// </summary>
	/// <param name="angle1">角度(ラジアン)</param>
	/// <param name="angle2">角度(ラジアン)</param>
	/// <returns>二つの角度の最短の差</returns>
	float GetAngleDiff(float angle1, float angle2);

	/// <summary>
	/// レイとカプセルの当たり判定の結果が入る構造体
	/// </summary>
	struct RayCapsuleResult
	{
		bool isHit = false;
		Vector3 hitPos;
		// 線分の最近点までの距離
		float dist = 0.0f;
	};

	/// <summary>
	/// レイとカプセルの当たり判定をする
	/// </summary>
	/// <param name="bottom">カプセルの線分の端点1</param>
	/// <param name="top">カプセルの線分の端点2</param>
	/// <param name="radius">カプセルの半径</param>
	/// <param name="start">レイの端点1</param>
	/// <param name="end">レイの端点2</param>
	/// <returns>当たり判定の結果</returns>
	RayCapsuleResult CheckHitLineCapsule(const Vector3& bottom, const Vector3& top, const float radius, const Vector3& start, const Vector3& end);
	/// <summary>
	/// レイと球の当たり判定をする
	/// </summary>
	/// <param name="pos">球の位置</param>
	/// <param name="radius">球の半径</param>
	/// <param name="start">レイの端点1</param>
	/// <param name="end">レイの端点2</param>
	/// <returns>当たり判定の結果</returns>
	RayCapsuleResult CheckHitLineSphere(const Vector3& pos, const float radius, const Vector3& start, const Vector3& end);

	/// <summary>
	/// csvを読み込み、配列に格納して返す。頭に#がある行は読み飛ばされる。
	/// </summary>
	/// <param name="filePath">読み込むcsvファイルのパス</param>
	/// <returns>情報が格納された配列</returns>
	std::vector<std::vector<std::wstring>> LoadCSV(const std::wstring& filePath);

	/// <summary>
	/// 3D空間に円を描画する。向きはY軸方向固定。
	/// </summary>
	/// <param name="pos">円の中心位置</param>
	/// <param name="radius">円の半径(ラジアン)</param>
	/// <param name="divNum">円を構成する線の分割数</param>
	/// <param name="color">円の色</param>
	void DrawCircle3D(const Vector3& pos, const float radius, const int divNum, const unsigned int color);

	/// <summary>
	/// 3D空間に扇形を描画する。向きはY軸方向固定。
	/// </summary>
	/// <param name="pos">扇の中心点の位置</param>
	/// <param name="angle">扇の向いている角度(ラジアン)</param>
	/// <param name="fanAngle">扇の中心角の大きさ(ラジアン)</param>
	/// <param name="radius">扇の半径</param>
	/// <param name="divNum">扇を構成する線の分割数</param>
	/// <param name="color">扇の色</param>
	void DrawFan3D(const Vector3& pos, float angle, float fanAngle, float radius, int divNum, unsigned int color);

	float DegreeToRadian(float digree);
	float RadianToDegree(float radian);

	/// <summary>
	/// csvのベクトル部分を読み込み、Vector3型にして返す
	/// </summary>
	/// <param name="row">読み込みたいベクトル部分が含まれた行</param>
	/// <param name="index">読み込みたいベクトル部分の最初の列</param>
	/// <returns>読み込んだベクトル</returns>
	Vector3 ReadVector3(const std::vector<std::wstring>& row, int index);

	/// <summary>
	/// 指定のフレームを越えた瞬間を取得する
	/// </summary>
	/// <param name="nowFrame">現在のフレーム</param>
	/// <param name="prevFrame">前のフレーム</param>
	/// <param name="checkFrame">越えた瞬間を取得したいフレーム</param>
	/// <returns>越えたかどうか</returns>
	bool CheckFrameTriggered(float nowFrame, float prevFrame, float checkFrame);
}