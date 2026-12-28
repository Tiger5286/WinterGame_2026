#pragma once

/// <summary>
/// オプションで変更できる設定を管理するシングルトンクラス
/// </summary>
class Settings
{
public:
	// 感度の段階(基準の段階のとき、元の感度と同じ速さになる)
	static constexpr int kMinSensitivityLevel = 1;
	static constexpr int kMaxSensitivityLevel = 10;
	static constexpr int kDefaultSensitivityLevel = 5;

	// 設定の中身(ここに書いた値が初期値になる)
	struct Data
	{
		bool isAimAssist = true;		// エイムアシストをするか
		bool isInvertCameraX = false;	// カメラの左右操作を反転するか
		bool isInvertCameraY = false;	// カメラの上下操作を反転するか
		int sensitivityLevel = kDefaultSensitivityLevel;	// カメラ感度(通常時)
		int aimSensitivityLevel = kDefaultSensitivityLevel;	// カメラ感度(エイム時)
		bool isFullScreen = true;		// フルスクリーンにするか
	};

public:
	static Settings& GetInstance();
	~Settings() = default;

private:
	Settings(const Settings&) = delete;
	Settings& operator=(const Settings&) = delete;
	Settings() = default;

public:
	/// <summary>
	/// 設定をファイルから読み込む。ファイルがない場合や読み込めない項目は初期値のままにする
	/// </summary>
	void Load();

	/// <summary>
	/// 設定をファイルに保存する
	/// </summary>
	void Save() const;

	Data& GetData() { return m_data; }

	// 元の感度に掛ける倍率を返す
	float GetSensitivityRate() const { return LevelToRate(m_data.sensitivityLevel); }
	float GetAimSensitivityRate() const { return LevelToRate(m_data.aimSensitivityLevel); }

private:
	static float LevelToRate(int level) { return static_cast<float>(level) / kDefaultSensitivityLevel; }

private:
	Data m_data;
};
