#ifndef RL360_PHYSICS_H
#define RL360_PHYSICS_H
#include <xtl.h>

struct RLVector3
{
    float x, y, z;
    RLVector3() : x(0), y(0), z(0) {}
    RLVector3(float px, float py, float pz) : x(px), y(py), z(pz) {}
};
struct CarInput
{
    float throttle;
    float steer;
    bool boost, jump, handbrake;
    CarInput() : throttle(0), steer(0), boost(false), jump(false), handbrake(false) {}
};
struct CarBody
{
    RLVector3 position, previousPosition;
    float yaw, boostAmount, jumpHoldTime;
    bool grounded, jumpWasDown;
    CarBody();
};
struct BallBody
{
    RLVector3 position, previousPosition;
    BallBody();
};
class Physics
{
public:
    Physics();
    void Reset();
    void Step(float dt, const CarInput& input);
    const CarBody& GetCar() const;
    const BallBody& GetBall() const;
private:
    CarBody m_car;
    BallBody m_ball;
    void IntegrateCar(float dt, const CarInput& input);
    void IntegrateBall(float dt);
    void ResolveArena(float dt);
    void ResolveCarBall(float dt);
};
#endif
