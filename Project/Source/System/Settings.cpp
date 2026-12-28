#include "Settings.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

namespace
{
	constexpr const wchar_t* kFilePath = L"option.csv";

	// ファイルに書く項目名
	constexpr const char* kAimAssist = "AimAssist";
	constexpr const char* kInvertCameraX = "InvertCameraX";
	constexpr const char* kInvertCameraY = "InvertCameraY";
	constexpr const char* kSensitivity = "Sensitivity";
	constexpr const char* kAimSensitivity = "AimSensitivity";
	constexpr const char* kFullScreen = "FullScreen";
}

Settings& Settings::GetInstance()
{
	static Settings instance;
	return instance;
}

void Settings::Load()
{
	std::ifstream file(kFilePath);
	// 初回起動時などファイルがなければ初期値のまま使う
	if (!file) return;

	std::string line;
	while (std::getline(file, line))
	{
		// 「項目名,値」の形で書かれている
		std::istringstream stream(line);
		std::string name;
		int value = 0;
		// 正しく読めない行は無視する
		if (!std::getline(stream, name, ',') || !(stream >> value)) continue;

		if (name == kAimAssist) m_data.isAimAssist = value != 0;
		else if (name == kInvertCameraX) m_data.isInvertCameraX = value != 0;
		else if (name == kInvertCameraY) m_data.isInvertCameraY = value != 0;
		else if (name == kSensitivity) m_data.sensitivityLevel = std::clamp(value, kMinSensitivityLevel, kMaxSensitivityLevel);
		else if (name == kAimSensitivity) m_data.aimSensitivityLevel = std::clamp(value, kMinSensitivityLevel, kMaxSensitivityLevel);
		else if (name == kFullScreen) m_data.isFullScreen = value != 0;
	}
}

void Settings::Save() const
{
	std::ofstream file(kFilePath);
	// 保存できなくてもゲームは続けられるので、何もせずに戻る
	if (!file) return;

	file << kAimAssist << ',' << m_data.isAimAssist << '\n';
	file << kInvertCameraX << ',' << m_data.isInvertCameraX << '\n';
	file << kInvertCameraY << ',' << m_data.isInvertCameraY << '\n';
	file << kSensitivity << ',' << m_data.sensitivityLevel << '\n';
	file << kAimSensitivity << ',' << m_data.aimSensitivityLevel << '\n';
	file << kFullScreen << ',' << m_data.isFullScreen << '\n';
}
