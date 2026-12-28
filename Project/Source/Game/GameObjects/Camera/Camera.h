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

    Camera();
    ~Camera() override = default;

    void Init() override;
    void Update() override;
    void Draw() override;

    void SetPlayer(std::weak_ptr<Player> pPlayer) { m_pPlayer = pPlayer; }

    Vector3 GetCameraTargetPos() const { return m_cameraTargetPos; }

    void AddRecoil(const Vector2& recoil);

	void SetTargetObjectPos(const std::optional<Vector3>& pos) { m_targetObjectPos = pos; }

	void SetBossAppearPos(const Vector3& pos) { m_bossAppearPos = pos; }
	void SetBossAppearTarget(const Vector3& target) { m_bossAppearTarget = target; }
	void SetBossDefeatPos(const Vector3& pos) { m_bossDefeatPos = pos; }
	void SetBossDefeatRotY(float rotY) { m_bossDefeatRotY = rotY; }

    // 指定した位置から周りをゆっくり見回す(プレイヤーがいないシーンでも使える)
    void StartLookAround(const Vector3& pos);

private:
    float m_fov = kDefaultFov;
    Vector3 m_cameraTargetPos = Vector3::Zero();    // カメラの注視点座標
    std::weak_ptr<Player> m_pPlayer;

    Vector2 m_recoil;

	// 狙っているオブジェクトの位置(無ければnullopt)(エイムアシスト処理に使う)
	std::optional<Vector3> m_targetObjectPos = std::nullopt;

    // ボス登場演出に使う位置、向き
	Vector3 m_bossAppearPos = Vector3::Zero();
	Vector3 m_bossAppearTarget = Vector3::Zero();
    // ボス撃破演出に使う位置
	Vector3 m_bossDefeatPos = Vector3::Zero();
    float m_bossDefeatRotY = 0.0f;

    // 地形との当たり判定をするかどうか(CollisionManagerがないシーンではfalseにする)
    bool m_isHitStage = true;

    friend class CameraState;
};

