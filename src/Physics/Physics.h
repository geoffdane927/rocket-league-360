#ifndef RL360_PHYSICS_H
#define RL360_PHYSICS_H
#include <xtl.h>
struct RLVector3 { float x,y,z; RLVector3():x(0),y(0),z(0){} RLVector3(float X,float Y,float Z):x(X),y(Y),z(Z){} };
struct CarInput { float throttle,steer,pitch,yaw,roll; bool boost,jump,handbrake,airRoll; CarInput():throttle(0),steer(0),pitch(0),yaw(0),roll(0),boost(false),jump(false),handbrake(false),airRoll(false){} };
struct CarBody { RLVector3 position,previousPosition,forward,right,up,angularVelocity,contactNormal; float boostAmount,boostTime,jumpHoldTime,airTimeSinceJump,wallContactTime,flipTime,flipPitch,flipRoll,handbrakeAmount; bool grounded,jumpWasDown,isJumping,isBoosting,isFlipping,hasJumped,hasDoubleJumped,hasFlipped,wallDriving; CarBody(); };
struct BallBody { RLVector3 position,previousPosition,angularVelocity; BallBody(); };
class Physics { public: Physics(); void Reset(); void Step(float dt,const CarInput& input); const CarBody& GetCar()const; const BallBody& GetBall()const; int GetGoalCount()const; float GetGoalPause()const; bool IsBoostPadActive(int index)const; private: CarBody m_car; BallBody m_ball; void IntegrateCar(float dt,const CarInput& input); void IntegrateBall(float dt); void ResolveArena(float dt); void ResolveCarBall(float dt); bool CheckGoal()const; void ResetPositions(); void UpdateBoostPads(float dt); float m_boostPadCooldown[34]; int m_goalCount; float m_goalPause; unsigned int m_tickCount; int m_lastBallHitTick; };
#endif
