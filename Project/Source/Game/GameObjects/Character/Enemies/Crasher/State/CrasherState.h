#pragma once
#include "Components/State/State.h"
#include <memory>

class Crasher;
class Player;

class CrasherState :
    public State<Crasher>
{
public:
    enum class ID
    {
        Idle,
        Move,
        Attack,
        Death,

        Num
    };

public:
    CrasherState(Crasher& crasher);
    virtual ~CrasherState();

    virtual void Enter() override = 0;
    virtual void Update() override = 0;
    virtual void Exit() override = 0;

    virtual ID GetID() const = 0;

protected:
    std::shared_ptr<Player> GetPlayer() const;
    void Die();
    void DropSpecialNode();
};
