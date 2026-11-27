#include "Physics.h"
#include <math.h>

static const float GRAVITY=650.0f, CAR_MASS=180.0f, BALL_MASS=30.0f;
static const float BALL_RADIUS=91.25f;
static const float CAR_LENGTH=118.01f, CAR_WIDTH=84.20f, CAR_HEIGHT=36.16f;
static const float HALF_LENGTH=CAR_LENGTH*0.5f, HALF_WIDTH=CAR_WIDTH*0.5f, HALF_HEIGHT=CAR_HEIGHT*0.5f;
static const float FIELD_HALF_WIDTH=4096.0f, FIELD_HALF_LENGTH=5120.0f;
static const float WALL_HEIGHT=2048.0f, GOAL_HALF_WIDTH=893.0f, GOAL_HEIGHT=642.0f, GOAL_DEPTH=880.0f;
static const float BALL_RESTITUTION=0.60f, FLOOR_RESTITUTION=0.18f, AIR_DRAG=0.03056f;
static const float BOOST_ACCEL=991.7f, DRIVE_ACCEL=1600.0f, REVERSE_ACCEL=900.0f;
static const float BRAKE_ACCEL=3500.0f, MAX_CAR_SPEED=2300.0f, MAX_UNBOOSTED_SPEED=1410.0f;
static const float MAX_BALL_SPEED=6000.0f;

static float Clamp(float v,float lo,float hi) { return v<lo?lo:(v>hi?hi:v); }
static float Dot(const RLVector3&a,const RLVector3&b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static float Length(const RLVector3&v) { return (float)sqrt(Dot(v,v)); }
static RLVector3 Add(const RLVector3&a,const RLVector3&b) { return RLVector3(a.x+b.x,a.y+b.y,a.z+b.z); }
static RLVector3 Sub(const RLVector3&a,const RLVector3&b) { return RLVector3(a.x-b.x,a.y-b.y,a.z-b.z); }
static RLVector3 Mul(const RLVector3&v,float s) { return RLVector3(v.x*s,v.y*s,v.z*s); }
static RLVector3 Normalize(const RLVector3&v) { float l=Length(v); return l>0.0001f?Mul(v,1.0f/l):RLVector3(0,1,0); }
static void LimitSpeed(RLVector3&v,float maxSpeed) { float s=Length(v); if(s>maxSpeed) v=Mul(v,maxSpeed/s); }
static RLVector3 Velocity(const RLVector3&p,const RLVector3&prev,float dt) { return Mul(Sub(p,prev),1.0f/dt); }
static void SetVelocity(RLVector3&p,RLVector3&prev,const RLVector3&v,float dt) { prev=Sub(p,Mul(v,dt)); }

CarBody::CarBody() : yaw(0),boostAmount(0.333f),jumpHoldTime(0),grounded(true),jumpWasDown(false)
{ position=RLVector3(0,HALF_HEIGHT,-900); previousPosition=position; }
BallBody::BallBody() { position=RLVector3(0,BALL_RADIUS+2,650); previousPosition=position; }
Physics::Physics() { Reset(); }
void Physics::Reset() { m_car=CarBody(); m_ball=BallBody(); }
const CarBody& Physics::GetCar() const { return m_car; }
const BallBody& Physics::GetBall() const { return m_ball; }

void Physics::Step(float dt,const CarInput&input)
{
    if(dt<=0.0f || dt>0.05f) return;
    IntegrateCar(dt,input);
    IntegrateBall(dt);
    ResolveArena(dt);
    ResolveCarBall(dt);
}

void Physics::IntegrateCar(float dt,const CarInput&input)
{
    RLVector3 v=Velocity(m_car.position,m_car.previousPosition,dt);
    RLVector3 forward((float)sin(m_car.yaw),0,(float)cos(m_car.yaw));
    RLVector3 right((float)cos(m_car.yaw),0,(float)-sin(m_car.yaw));
    float forwardSpeed=Dot(v,forward);

    if(m_car.grounded)
    {
        float speedFactor=Clamp((float)fabs(forwardSpeed)/700.0f,0.12f,1.0f);
        float reverseFactor=forwardSpeed < -10.0f ? -0.65f : 1.0f;
        float steerRate=1.65f*speedFactor*reverseFactor;
        if(input.handbrake) steerRate*=1.8f;
        if((float)fabs(forwardSpeed)>15.0f)
            m_car.yaw+=input.steer*steerRate*dt;

        forward=RLVector3((float)sin(m_car.yaw),0,(float)cos(m_car.yaw));
        right=RLVector3((float)cos(m_car.yaw),0,(float)-sin(m_car.yaw));
        v=Velocity(m_car.position,m_car.previousPosition,dt);
        forwardSpeed=Dot(v,forward);

        float sideSpeed=Dot(v,right);
        float grip=input.handbrake?2.0f:12.0f;
        v=Sub(v,Mul(right,sideSpeed*Clamp(grip*dt,0,1)));

        float acceleration=0.0f;
        if(input.throttle>0.0f && forwardSpeed<MAX_UNBOOSTED_SPEED)
            acceleration=DRIVE_ACCEL*input.throttle;
        else if(input.throttle<0.0f && forwardSpeed>-MAX_UNBOOSTED_SPEED*0.55f)
            acceleration=REVERSE_ACCEL*input.throttle;
        bool boosting=input.boost && m_car.boostAmount>0.0f;
        if(boosting)
        {
            acceleration+=BOOST_ACCEL;
            m_car.boostAmount-=0.333f*dt;
            if(m_car.boostAmount<0) m_car.boostAmount=0;
        }
        if(input.handbrake && (float)fabs(forwardSpeed)>1.0f)
        {
            float brake=Clamp(BRAKE_ACCEL*dt,0,(float)fabs(forwardSpeed));
            v=Sub(v,Mul(forward,forwardSpeed>0?brake:-brake));
        }

        // Feed tyre grip/braking-adjusted velocity back into Verlet's
        // previous-position history before advancing the position.
        SetVelocity(m_car.position,m_car.previousPosition,v,dt);
        RLVector3 a=Mul(forward,acceleration);
        RLVector3 next=Add(m_car.position,
            Add(Mul(Sub(m_car.position,m_car.previousPosition),0.995f),Mul(a,dt*dt)));
        next.y=HALF_HEIGHT;
        m_car.previousPosition=m_car.position;
        m_car.position=next;
        m_car.grounded=true;

        v=Velocity(m_car.position,m_car.previousPosition,dt);
        LimitSpeed(v,MAX_CAR_SPEED);
        v.y=0;
        SetVelocity(m_car.position,m_car.previousPosition,v,dt);

        if(input.jump && !m_car.jumpWasDown)
        {
            v=Velocity(m_car.position,m_car.previousPosition,dt);
            v.y+=52500.0f/CAR_MASS;
            SetVelocity(m_car.position,m_car.previousPosition,v,dt);
            m_car.grounded=false;
            m_car.jumpHoldTime=0;
        }
    }
    else
    {
        RLVector3 a(0,-GRAVITY,0);
        bool boosting=input.boost && m_car.boostAmount>0.0f;
        if(boosting)
        {
            a=Add(a,Mul(forward,BOOST_ACCEL));
            m_car.boostAmount-=0.333f*dt;
            if(m_car.boostAmount<0) m_car.boostAmount=0;
        }
        if(input.jump && m_car.jumpHoldTime<0.2f)
        {
            a.y+=262500.0f/CAR_MASS;
            m_car.jumpHoldTime+=dt;
        }
        RLVector3 next=Add(m_car.position,
            Add(Mul(Sub(m_car.position,m_car.previousPosition),0.999f),Mul(a,dt*dt)));
        m_car.previousPosition=m_car.position;
        m_car.position=next;
        v=Velocity(m_car.position,m_car.previousPosition,dt);
        LimitSpeed(v,MAX_CAR_SPEED);
        SetVelocity(m_car.position,m_car.previousPosition,v,dt);
    }
    m_car.jumpWasDown=input.jump;
}

void Physics::IntegrateBall(float dt)
{
    RLVector3 a(0,-GRAVITY,0);
    RLVector3 next=Add(m_ball.position,
        Add(Mul(Sub(m_ball.position,m_ball.previousPosition),(float)exp(-AIR_DRAG*dt)),
            Mul(a,dt*dt)));
    m_ball.previousPosition=m_ball.position;
    m_ball.position=next;
    RLVector3 v=Velocity(m_ball.position,m_ball.previousPosition,dt);
    LimitSpeed(v,MAX_BALL_SPEED);
    SetVelocity(m_ball.position,m_ball.previousPosition,v,dt);
}

void Physics::ResolveArena(float dt)
{
    RLVector3 cv=Velocity(m_car.position,m_car.previousPosition,dt);
    if(m_car.position.y<HALF_HEIGHT)
    {
        m_car.position.y=HALF_HEIGHT;
        if(cv.y<0) cv.y=0;
        m_car.grounded=true;
        SetVelocity(m_car.position,m_car.previousPosition,cv,dt);
    }

    float carX=FIELD_HALF_WIDTH-HALF_WIDTH;
    if(m_car.position.x < -carX) { m_car.position.x=-carX; cv.x=0; SetVelocity(m_car.position,m_car.previousPosition,cv,dt); }
    if(m_car.position.x >  carX) { m_car.position.x= carX; cv.x=0; SetVelocity(m_car.position,m_car.previousPosition,cv,dt); }

    bool carGoal=(float)fabs(m_car.position.x)<GOAL_HALF_WIDTH-HALF_WIDTH &&
                 m_car.position.y<GOAL_HEIGHT-HALF_HEIGHT;
    if(!carGoal)
    {
        float zLimit=FIELD_HALF_LENGTH-HALF_LENGTH;
        if(m_car.position.z < -zLimit) { m_car.position.z=-zLimit; cv=Velocity(m_car.position,m_car.previousPosition,dt); cv.z=0; SetVelocity(m_car.position,m_car.previousPosition,cv,dt); }
        if(m_car.position.z >  zLimit) { m_car.position.z= zLimit; cv=Velocity(m_car.position,m_car.previousPosition,dt); cv.z=0; SetVelocity(m_car.position,m_car.previousPosition,cv,dt); }
    }
    else
    {
        float goalLimit=FIELD_HALF_LENGTH+GOAL_DEPTH-HALF_LENGTH;
        if(m_car.position.z < -goalLimit) { m_car.position.z=-goalLimit; cv=Velocity(m_car.position,m_car.previousPosition,dt); cv.z=0; SetVelocity(m_car.position,m_car.previousPosition,cv,dt); }
        if(m_car.position.z >  goalLimit) { m_car.position.z= goalLimit; cv=Velocity(m_car.position,m_car.previousPosition,dt); cv.z=0; SetVelocity(m_car.position,m_car.previousPosition,cv,dt); }
        float gx=GOAL_HALF_WIDTH-HALF_WIDTH;
        if(m_car.position.x < -gx) { m_car.position.x=-gx; cv=Velocity(m_car.position,m_car.previousPosition,dt); cv.x=0; SetVelocity(m_car.position,m_car.previousPosition,cv,dt); }
        if(m_car.position.x > gx) { m_car.position.x=gx; cv=Velocity(m_car.position,m_car.previousPosition,dt); cv.x=0; SetVelocity(m_car.position,m_car.previousPosition,cv,dt); }
    }

    float bx=FIELD_HALF_WIDTH-BALL_RADIUS;
    if(m_ball.position.x < -bx || m_ball.position.x > bx)
    {
        m_ball.position.x=Clamp(m_ball.position.x,-bx,bx);
        RLVector3 v=Velocity(m_ball.position,m_ball.previousPosition,dt);
        v.x=-v.x*BALL_RESTITUTION;
        SetVelocity(m_ball.position,m_ball.previousPosition,v,dt);
    }

    bool ballGoal=(float)fabs(m_ball.position.x)<GOAL_HALF_WIDTH-BALL_RADIUS &&
                  m_ball.position.y<GOAL_HEIGHT-BALL_RADIUS;
    if(!ballGoal && (m_ball.position.z < -FIELD_HALF_LENGTH+BALL_RADIUS ||
                     m_ball.position.z > FIELD_HALF_LENGTH-BALL_RADIUS))
    {
        m_ball.position.z=Clamp(m_ball.position.z,-FIELD_HALF_LENGTH+BALL_RADIUS,
                                              FIELD_HALF_LENGTH-BALL_RADIUS);
        RLVector3 v=Velocity(m_ball.position,m_ball.previousPosition,dt);
        v.z=-v.z*BALL_RESTITUTION;
        SetVelocity(m_ball.position,m_ball.previousPosition,v,dt);
    }
    else if(ballGoal)
    {
        float goalX=GOAL_HALF_WIDTH-BALL_RADIUS;
        if(m_ball.position.x < -goalX || m_ball.position.x > goalX)
        {
            m_ball.position.x=Clamp(m_ball.position.x,-goalX,goalX);
            RLVector3 v=Velocity(m_ball.position,m_ball.previousPosition,dt);
            v.x=-v.x*BALL_RESTITUTION;
            SetVelocity(m_ball.position,m_ball.previousPosition,v,dt);
        }
        float goalBack=FIELD_HALF_LENGTH+GOAL_DEPTH-BALL_RADIUS;
        if(m_ball.position.z < -goalBack || m_ball.position.z > goalBack)
        {
            m_ball.position.z=Clamp(m_ball.position.z,-goalBack,goalBack);
            RLVector3 v=Velocity(m_ball.position,m_ball.previousPosition,dt);
            v.z=-v.z*BALL_RESTITUTION;
            SetVelocity(m_ball.position,m_ball.previousPosition,v,dt);
        }
        if(m_ball.position.y>GOAL_HEIGHT-BALL_RADIUS)
        {
            m_ball.position.y=GOAL_HEIGHT-BALL_RADIUS;
            RLVector3 v=Velocity(m_ball.position,m_ball.previousPosition,dt);
            if(v.y>0) v.y=-v.y*BALL_RESTITUTION;
            SetVelocity(m_ball.position,m_ball.previousPosition,v,dt);
        }
    }

    if(m_ball.position.y<BALL_RADIUS)
    {
        m_ball.position.y=BALL_RADIUS;
        RLVector3 v=Velocity(m_ball.position,m_ball.previousPosition,dt);
        if(v.y<0) v.y=-v.y*FLOOR_RESTITUTION;
        if((float)fabs(v.y)<25.0f) v.y=0;
        SetVelocity(m_ball.position,m_ball.previousPosition,v,dt);
    }
    if(m_ball.position.y>WALL_HEIGHT-BALL_RADIUS)
    {
        m_ball.position.y=WALL_HEIGHT-BALL_RADIUS;
        RLVector3 v=Velocity(m_ball.position,m_ball.previousPosition,dt);
        if(v.y>0) v.y=-v.y*BALL_RESTITUTION;
        SetVelocity(m_ball.position,m_ball.previousPosition,v,dt);
    }
}

void Physics::ResolveCarBall(float dt)
{
    float s=(float)sin(m_car.yaw), c=(float)cos(m_car.yaw);
    RLVector3 delta=Sub(m_ball.position,m_car.position);
    float lx=delta.x*c-delta.z*s;
    float lz=delta.x*s+delta.z*c;
    float qx=Clamp(lx,-HALF_WIDTH,HALF_WIDTH);
    float qy=Clamp(delta.y,-HALF_HEIGHT,HALF_HEIGHT);
    float qz=Clamp(lz,-HALF_LENGTH,HALF_LENGTH);
    float dx=lx-qx, dy=delta.y-qy, dz=lz-qz;
    float d2=dx*dx+dy*dy+dz*dz;
    if(d2>=BALL_RADIUS*BALL_RADIUS) return;

    float distance=(float)sqrt(d2);
    RLVector3 localNormal=distance>0.001f
        ? RLVector3(dx/distance,dy/distance,dz/distance) : RLVector3(0,1,0);
    RLVector3 n(localNormal.x*c+localNormal.z*s,localNormal.y,
                -localNormal.x*s+localNormal.z*c);

    // Capture pre-correction velocities. Positional separation must not be
    // mistaken for physical velocity when the Verlet history is reconstructed.
    RLVector3 carV=Velocity(m_car.position,m_car.previousPosition,dt);
    RLVector3 ballV=Velocity(m_ball.position,m_ball.previousPosition,dt);
    float closing=Dot(Sub(ballV,carV),n);
    float penetration=BALL_RADIUS-distance;
    m_ball.position=Add(m_ball.position,Mul(n,penetration+0.02f));

    if(closing<0.0f)
    {
        float impulse=-(1.0f+BALL_RESTITUTION)*closing/(1.0f/CAR_MASS+1.0f/BALL_MASS);
        carV=Sub(carV,Mul(n,impulse/CAR_MASS));
        ballV=Add(ballV,Mul(n,impulse/BALL_MASS));
    }
    SetVelocity(m_car.position,m_car.previousPosition,carV,dt);
    SetVelocity(m_ball.position,m_ball.previousPosition,ballV,dt);
}
