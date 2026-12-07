#pragma once
#include "Components/State/State.h"
#include "Utility/Vector2.h"
#include "Utility/Vector3.h"
#include <memory>
#include <optional>

class Camera;
class Player;

class CameraState :
    public State<Camera>
{
public:
    enum class ID
    {
        Free,

        Num
    };

public:
    CameraState(Camera& camera);
    virtual ~CameraState();

    virtual void Enter() override = 0;
    virtual void Update() override = 0;
    virtual void Exit() override = 0;

    virtual ID GetID() const = 0;

protected:	// ステートが使っていいカメラのメンバ
    std::shared_ptr<Player> GetPlayer() const;
    const std::optional<Vector3>& GetTargetObjectPos() const;

    float GetFov() const;
    void SetFov(float fov);

    Vector2& GetRecoil();
};
