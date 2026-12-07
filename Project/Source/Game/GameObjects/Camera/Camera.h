#pragma once
#include "../GameObject.h"
#include "Utility/Vector3.h"
#include "Utility/Vector2.h"
#include <optional>

class Player;

class Camera :
    public GameObject
{
public:
    static constexpr float kDefaultFov = 3.141592f / 180 * 60;

    Camera() = default;
    ~Camera() override = default;

    void Init() override;
    void Update() override;
    void Draw() override;

    void SetPlayer(std::weak_ptr<Player> pPlayer) { m_pPlayer = pPlayer; }

    Vector3 GetCameraTargetPos() const { return m_cameraTargetPos; }

    void AddRecoil(const Vector2& recoil);

	void SetTargetObjectPos(const std::optional<Vector3>& pos) { m_targetObjectPos = pos; }

private:
	void AimFriction(); // エイムアシスト(感度を下げる)
    void AimMagnetism();    // エイムアシスト(吸いつき)
    void Control();

    

private:
    float m_fov = kDefaultFov;
	float m_sensitivity = 0.0f;
    Vector3 m_cameraTargetPos = Vector3::Zero();
    std::weak_ptr<Player> m_pPlayer;

    Vector2 m_recoil;

	// 狙っているオブジェクトの位置(無ければnullopt)(エイムアシスト処理に使う)
	std::optional<Vector3> m_targetObjectPos = std::nullopt;
};

