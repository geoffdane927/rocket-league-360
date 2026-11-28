#include "Physics.h"
#include <math.h>
static const float PI=3.14159265358979323846f,GRAVITY=650,CAR_MASS=180,BALL_MASS=30,BALL_RADIUS=91.25f;
static const float HL=60.2535f,HW=43.3497f,HH=19.32955f,FIELD_X=4096,FIELD_Z=5120,WALL_TOP=2048,GOAL_W=893,GOAL_H=642,GOAL_D=880;
static const float CAR_MAX_SPEED=2300,BALL_MAX_SPEED=6000,BOOST_USE=.333f,BOOST_GROUND=991.6667f,BOOST_AIR=1058.3333f,DRIVE_TORQUE=288000,BRAKE_TORQUE=10500,JUMP_IMPULSE=52500,JUMP_FORCE=262500,BALL_RESTITUTION=.60f;
static const float BALL_ROLLING_DRAG=0.65f,BALL_AIR_DRAG=0.03f,BALL_WALL_RESTITUTION=0.25f,BALL_FRICTION=0.35f;
static const float COAST_DECEL=525.0f,BRAKE_DECEL=3500.0f,BOOST_MIN_TIME=.10f,HITBOX_OFFSET_FORWARD=13.8757f,HITBOX_OFFSET_UP=20.755f,CARBALL_RESTITUTION=0.0f,CARBALL_FRICTION=2.0f;
static float Clamp(float x,float a,float b){return x<a?a:(x>b?b:x);} static float Abs(float x){return (float)fabs(x);} static float Dot(const RLVector3&a,const RLVector3&b){return a.x*b.x+a.y*b.y+a.z*b.z;} static float Len(const RLVector3&v){return (float)sqrt(Dot(v,v));}
static RLVector3 Add(const RLVector3&a,const RLVector3&b){return RLVector3(a.x+b.x,a.y+b.y,a.z+b.z);} static RLVector3 Sub(const RLVector3&a,const RLVector3&b){return RLVector3(a.x-b.x,a.y-b.y,a.z-b.z);} static RLVector3 Mul(const RLVector3&v,float s){return RLVector3(v.x*s,v.y*s,v.z*s);} static RLVector3 Cross(const RLVector3&a,const RLVector3&b){return RLVector3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);} static RLVector3 Norm(const RLVector3&v){float l=Len(v);return l>.0001f?Mul(v,1/l):RLVector3(0,1,0);}
static RLVector3 Vel(const RLVector3&p,const RLVector3&o,float dt){return Mul(Sub(p,o),1/dt);} static void SetVel(RLVector3&p,RLVector3&o,const RLVector3&v,float dt){o=Sub(p,Mul(v,dt));} static void Limit(RLVector3&v,float cap){float s=Len(v);if(s>cap)v=Mul(v,cap/s);} static float Lerp(float a,float b,float t){return a+(b-a)*t;}
static float Curve(float x,const float*xs,const float*ys,int n){if(x<=xs[0])return ys[0];for(int i=1;i<n;++i)if(x<=xs[i])return Lerp(ys[i-1],ys[i],(x-xs[i-1])/(xs[i]-xs[i-1]));return ys[n-1];}
static bool UpdateBoost(CarBody&c,const CarInput&i,float dt){if(i.boost&&c.boostAmount>0){c.isBoosting=true;c.boostTime=BOOST_MIN_TIME;}else if(c.isBoosting){c.boostTime-=dt;if(c.boostTime<=0)c.isBoosting=false;}if(c.isBoosting&&c.boostAmount>0){c.boostAmount=Clamp(c.boostAmount-BOOST_USE*dt,0,1);return true;}c.isBoosting=false;return false;}
static RLVector3 Rotate(const RLVector3&v,const RLVector3&axis,float a){RLVector3 n=Norm(axis);float c=(float)cos(a),s=(float)sin(a);return Add(Add(Mul(v,c),Mul(Cross(n,v),s)),Mul(n,Dot(n,v)*(1-c)));}
static void RotateCar(CarBody&c,const RLVector3&axis,float a){
 c.forward=Norm(Rotate(c.forward,axis,a));
 c.right=Rotate(c.right,axis,a);
 c.right=Norm(Sub(c.right,Mul(c.forward,Dot(c.right,c.forward))));
 c.up=Norm(Cross(c.forward,c.right));
 c.right=Norm(Cross(c.up,c.forward));
}
static void AlignUp(CarBody&c,const RLVector3&normal,float dt){float d=Clamp(Dot(c.up,normal),-1,1),a=(float)acos(d);if(a>.0001f){RLVector3 axis=Cross(c.up,normal);if(Len(axis)<.001f)axis=c.right;RotateCar(c,axis,Clamp(a,0,5*dt));}}
static float Support(const CarBody&c,const RLVector3&direction){return Abs(Dot(c.right,direction))*HW+Abs(Dot(c.up,direction))*HH+Abs(Dot(c.forward,direction))*HL+Dot(Add(Mul(c.forward,HITBOX_OFFSET_FORWARD),Mul(c.up,HITBOX_OFFSET_UP)),direction);}
CarBody::CarBody():boostAmount(.333f),boostTime(0),jumpHoldTime(0),airTimeSinceJump(0),wallContactTime(0),flipTime(0),flipPitch(0),flipRoll(0),handbrakeAmount(0),grounded(true),jumpWasDown(false),isJumping(false),isBoosting(false),isFlipping(false),hasJumped(false),hasDoubleJumped(false),hasFlipped(false),wallDriving(false){position=RLVector3(0,17.0f,-900);previousPosition=position;forward=RLVector3(0,0,1);right=RLVector3(1,0,0);up=RLVector3(0,1,0);angularVelocity=RLVector3(0,0,0);contactNormal=up;}
BallBody::BallBody(){position=RLVector3(0,93.15f,0);previousPosition=position;angularVelocity=RLVector3(0,0,0);}
Physics::Physics():m_goalCount(0),m_goalPause(0),m_tickCount(0),m_lastBallHitTick(-1000){Reset();} void Physics::Reset(){m_goalCount=0;m_goalPause=0;m_tickCount=0;m_lastBallHitTick=-1000;ResetPositions();} void Physics::ResetPositions(){m_car=CarBody();m_ball=BallBody();for(int i=0;i<34;++i)m_boostPadCooldown[i]=0;} const CarBody&Physics::GetCar()const{return m_car;} const BallBody&Physics::GetBall()const{return m_ball;} int Physics::GetGoalCount()const{return m_goalCount;} float Physics::GetGoalPause()const{return m_goalPause;} bool Physics::IsBoostPadActive(int index)const{return index>=0&&index<34&&m_boostPadCooldown[index]<=0;} bool Physics::CheckGoal()const{const RLVector3&p=m_ball.position;bool mouth=Abs(p.x)<GOAL_W-BALL_RADIUS&&p.y>BALL_RADIUS&&p.y<GOAL_H-BALL_RADIUS;return mouth&&(p.z>FIELD_Z+BALL_RADIUS||p.z< -FIELD_Z-BALL_RADIUS);}
void Physics::Step(float dt,const CarInput&i){if(dt<=0||dt>.05f)return;if(m_goalPause>0){m_goalPause-=dt;if(m_goalPause<=0)ResetPositions();return;}++m_tickCount;IntegrateCar(dt,i);IntegrateBall(dt);if(CheckGoal()){++m_goalCount;m_goalPause=1.50f;return;}ResolveArena(dt);ResolveCarBall(dt);UpdateBoostPads(dt);}
void Physics::IntegrateCar(float dt,const CarInput&i){
 CarBody&c=m_car;RLVector3 v=Vel(c.position,c.previousPosition,dt);float fs=Dot(v,c.forward);bool edge=i.jump&&!c.jumpWasDown;
 if(i.handbrake)c.handbrakeAmount=Clamp(c.handbrakeAmount+5.0f*dt,0,1);else c.handbrakeAmount=Clamp(c.handbrakeAmount-2.0f*dt,0,1);
 if(c.grounded){
  c.hasDoubleJumped=false;c.hasFlipped=false;c.isFlipping=false;c.flipTime=0;
  if(!i.jump){c.isJumping=false;c.hasJumped=false;c.jumpHoldTime=0;c.airTimeSinceJump=0;}
  static const float sx[6]={0,500,1000,1500,1750,3000},sy[6]={.53356f,.31930f,.18203f,.10570f,.08507f,.03454f};
  static const float psx[2]={0,2500},psy[2]={.39235f,.12610f};
  float angle=Curve(Abs(fs),sx,sy,6),slideAngle=Curve(Abs(fs),psx,psy,2);
  angle=Lerp(angle,slideAngle,c.handbrakeAmount);
  float yawRate=Abs(fs)>1?(float)tan(angle)*fs/80*i.steer:0;RotateCar(c,c.up,yawRate*dt);
  fs=Dot(v,c.forward);float side=Dot(v,c.right);
  float lateralRetention=Lerp(.82f,.98f,c.handbrakeAmount);
  v=Sub(v,Mul(c.right,side*(1-(float)pow(lateralRetention,dt*120))));
  static const float dx[3]={0,1400,1410},dy[3]={1,.1f,0};float drive=Curve(Abs(fs),dx,dy,3);
  float throttle=(i.boost&&c.boostAmount>0)?1.0f:i.throttle;float accel=0;
  if(Abs(throttle)<.02f){float amount=Clamp(COAST_DECEL*dt,0,Abs(fs));accel=fs>0?-amount/dt:(fs<0?amount/dt:0);}
  else if(fs*throttle<0&&Abs(fs)>100){float amount=Clamp(BRAKE_DECEL*dt,0,Abs(fs));accel=fs>0?-amount/dt:amount/dt;}
  else accel=1600.0f*drive*throttle;
  RLVector3 a=Mul(c.forward,accel);
  if(UpdateBoost(c,i,dt))a=Add(a,Mul(c.forward,BOOST_GROUND));
  RLVector3 gravity(0,-GRAVITY,0);gravity=Sub(gravity,Mul(c.contactNormal,Dot(gravity,c.contactNormal)));a=Add(a,gravity);
  a=Sub(a,Mul(c.contactNormal,Dot(a,c.contactNormal)));
  SetVel(c.position,c.previousPosition,v,dt);
  RLVector3 next=Add(c.position,Add(Sub(c.position,c.previousPosition),Mul(a,dt*dt)));c.previousPosition=c.position;c.position=next;
  v=Vel(c.position,c.previousPosition,dt);Limit(v,CAR_MAX_SPEED);SetVel(c.position,c.previousPosition,v,dt);
  c.wallContactTime+=dt;c.airTimeSinceJump=0;
  if(edge){v=Vel(c.position,c.previousPosition,dt);v=Add(v,Mul(c.up,JUMP_IMPULSE/CAR_MASS));SetVel(c.position,c.previousPosition,v,dt);c.grounded=false;c.hasJumped=true;c.isJumping=true;c.hasDoubleJumped=false;c.hasFlipped=false;c.jumpHoldTime=0;c.airTimeSinceJump=0;}
 }else{
  c.airTimeSinceJump+=c.hasJumped&&!c.isJumping?dt:0;
  RLVector3 a(0,-GRAVITY,0);
  if(UpdateBoost(c,i,dt))a=Add(a,Mul(c.forward,BOOST_AIR));
  if(c.isJumping){
   if(c.jumpHoldTime<.025f||(i.jump&&c.jumpHoldTime<.20f)){float jumpScale=c.jumpHoldTime<.025f?.62f:1.0f;a=Add(a,Mul(c.up,(JUMP_FORCE/CAR_MASS)*jumpScale));c.jumpHoldTime+=dt;}
   else c.isJumping=false;
  }
  a=Add(a,Mul(c.forward,i.throttle*(12000.0f/CAR_MASS)));
  const float torqueScale=0.0958738f;
  if(c.hasFlipped)c.flipTime+=dt;
  c.isFlipping=c.hasFlipped&&c.flipTime<.65f;
  float pitchTorqueScale=c.hasFlipped&&c.flipTime<.95f?0.0f:1.0f;
  if(c.isFlipping){
   float flipPitchScale=1.0f;
   bool flipCancel=c.flipPitch!=0&&i.pitch!=0&&((c.flipPitch>0)==(i.pitch>0));
   if(flipCancel)flipPitchScale=1.0f-Abs(i.pitch);
   c.angularVelocity.x+=c.flipPitch*224.0f*flipPitchScale*dt;
   c.angularVelocity.z+=c.flipRoll*260.0f*dt;
   if(flipCancel){
    c.angularVelocity.y+=(i.yaw*95.0f-c.angularVelocity.y*20.0f*(1.0f-Abs(i.yaw)))*torqueScale*dt;
    c.angularVelocity.z+=(-i.roll*400.0f-c.angularVelocity.z*50.0f)*torqueScale*dt;
   }
  }else{
   c.angularVelocity.x+=(-i.pitch*130.0f*pitchTorqueScale-c.angularVelocity.x*30.0f*(1.0f-Abs(i.pitch*pitchTorqueScale)))*torqueScale*dt;
   c.angularVelocity.y+=( i.yaw*95.0f-c.angularVelocity.y*20.0f*(1.0f-Abs(i.yaw)))*torqueScale*dt;
   c.angularVelocity.z+=(-i.roll*400.0f-c.angularVelocity.z*50.0f)*torqueScale*dt;
  }
  Limit(c.angularVelocity,5.5f);
  RotateCar(c,c.right,c.angularVelocity.x*dt);RotateCar(c,c.up,c.angularVelocity.y*dt);RotateCar(c,c.forward,c.angularVelocity.z*dt);
  RLVector3 next=Add(c.position,Add(Sub(c.position,c.previousPosition),Mul(a,dt*dt)));c.previousPosition=c.position;c.position=next;
  v=Vel(c.position,c.previousPosition,dt);if(c.isFlipping&&c.flipTime>=.15f&&(v.y<0||c.flipTime<.21f))v.y*=(float)pow(.65f,dt*120.0f);Limit(v,CAR_MAX_SPEED);SetVel(c.position,c.previousPosition,v,dt);
  if(edge&&c.hasJumped&&c.airTimeSinceJump<1.25f&&!c.hasDoubleJumped&&!c.hasFlipped){
   float mag=Abs(i.pitch)+Abs(i.yaw)+Abs(i.roll);
   if(mag<.5f){v=Vel(c.position,c.previousPosition,dt);v=Add(v,Mul(c.up,JUMP_IMPULSE/CAR_MASS));SetVel(c.position,c.previousPosition,v,dt);c.hasDoubleJumped=true;}
   else{
    float dodgeX=-i.pitch,dodgeY=i.yaw+i.roll,dodgeLen=(float)sqrt(dodgeX*dodgeX+dodgeY*dodgeY);
    if(dodgeLen>.001f){dodgeX/=dodgeLen;dodgeY/=dodgeLen;}
    if(Abs(dodgeX)<.1f)dodgeX=0;if(Abs(dodgeY)<.1f)dodgeY=0;
    float speedRatio=Clamp(Abs(fs)/CAR_MAX_SPEED,0,1);
    bool backwards=Abs(fs)<100.0f?dodgeX<0.0f:((dodgeX>=0.0f)!=(fs>=0.0f));
    float forwardScale=backwards?1.0f+1.5f*speedRatio:1.0f;
    float sideScale=1.0f+.9f*speedRatio;
    float impulseForward=500.0f*dodgeX*forwardScale;
    float impulseSide=500.0f*dodgeY*sideScale;
    if(backwards)impulseForward*=16.0f/15.0f;
    RLVector3 dodgeImpulse=Add(Mul(c.forward,impulseForward),Mul(c.right,impulseSide));
    v=Vel(c.position,c.previousPosition,dt);v=Add(v,dodgeImpulse);SetVel(c.position,c.previousPosition,v,dt);
    c.flipPitch=dodgeX;c.flipRoll=-dodgeY;c.flipTime=0;c.isFlipping=true;c.hasFlipped=true;
   }
  }
 }
 c.jumpWasDown=i.jump;
}
void Physics::IntegrateBall(float dt){RLVector3 v=Vel(m_ball.position,m_ball.previousPosition,dt);v=Add(v,RLVector3(0,-GRAVITY*dt,0));v=Mul(v,(float)exp(-BALL_AIR_DRAG*dt));Limit(v,BALL_MAX_SPEED);SetVel(m_ball.position,m_ball.previousPosition,v,dt);m_ball.position=Add(m_ball.position,Mul(v,dt));m_ball.angularVelocity=Mul(m_ball.angularVelocity,(float)exp(-.30f*dt));Limit(m_ball.angularVelocity,6.0f);}
void Physics::ResolveArena(float dt){
 CarBody&c=m_car;RLVector3 cv=Vel(c.position,c.previousPosition,dt),n(0,1,0);float best=1e9f,plane=0,support=0;int surface=0;
 float d=c.position.y-17.0f;
 if(d>=-8&&d<best){best=d;n=RLVector3(0,1,0);plane=17.0f;surface=1;}
 support=Support(c,RLVector3(0,1,0));d=WALL_TOP-c.position.y-support;
 if(d>=-8&&d<best){best=d;n=RLVector3(0,-1,0);plane=WALL_TOP-support;surface=2;}
 support=Support(c,RLVector3(1,0,0));d=FIELD_X-c.position.x-support;
 if(d>=-8&&d<best){best=d;n=RLVector3(-1,0,0);plane=FIELD_X-support;surface=3;}
 support=Support(c,RLVector3(-1,0,0));d=FIELD_X+c.position.x-support;
 if(d>=-8&&d<best){best=d;n=RLVector3(1,0,0);plane=-FIELD_X+support;surface=4;}
 support=Support(c,RLVector3(0,0,1));d=FIELD_Z-c.position.z-support;
 if(d>=-8&&d<best){best=d;n=RLVector3(0,0,-1);plane=FIELD_Z-support;surface=5;}
 support=Support(c,RLVector3(0,0,-1));d=FIELD_Z+c.position.z-support;
 if(d>=-8&&d<best){best=d;n=RLVector3(0,0,1);plane=-FIELD_Z+support;surface=6;}
 bool goal=Abs(c.position.x)<GOAL_W-HW&&c.position.y<GOAL_H-HH;
 if((surface==5||surface==6)&&goal)best=1e9f;
 if(best<45&&best>-8&&Dot(c.up,n)>-.2f&&Dot(cv,n)<150.0f){
  c.position=Sub(c.position,Mul(n,best));AlignUp(c,n,dt);c.contactNormal=n;c.grounded=true;c.wallDriving=surface!=1;c.wallContactTime+=dt;
  float vn=Dot(cv,n);if(vn<0)cv=Sub(cv,Mul(n,vn));
  if(surface!=1)cv=Sub(cv,Mul(n,Clamp(1.5f*dt,0,.08f)));
  SetVel(c.position,c.previousPosition,cv,dt);
 }else{c.grounded=false;c.wallDriving=false;c.contactNormal=RLVector3(0,0,0);}
 RLVector3 bv=Vel(m_ball.position,m_ball.previousPosition,dt);float bx=FIELD_X-BALL_RADIUS;
 if(m_ball.position.x < -bx||m_ball.position.x>bx){
  m_ball.position.x=Clamp(m_ball.position.x,-bx,bx);
  bv.x=-bv.x*BALL_WALL_RESTITUTION;
  // Dampen upward carry on impact so a wall hit does not keep the ball aloft.
  bv.y*=bv.y>0?.20f:.70f;bv.z*=.82f;
 }
 bool bg=Abs(m_ball.position.x)<GOAL_W-BALL_RADIUS&&m_ball.position.y<GOAL_H-BALL_RADIUS;
 if(!bg&&(m_ball.position.z < -FIELD_Z+BALL_RADIUS||m_ball.position.z>FIELD_Z-BALL_RADIUS)){
  m_ball.position.z=Clamp(m_ball.position.z,-FIELD_Z+BALL_RADIUS,FIELD_Z-BALL_RADIUS);
  bv.z=-bv.z*BALL_WALL_RESTITUTION;bv.x*=.82f;
  bv.y*=bv.y>0?.20f:.70f;
 }
 if(bg){float back=FIELD_Z+GOAL_D-BALL_RADIUS;if(m_ball.position.z < -back||m_ball.position.z>back){m_ball.position.z=Clamp(m_ball.position.z,-back,back);bv.z=-bv.z*BALL_RESTITUTION;}}
 // Treat the floor as a persistent contact, not just a vertical bounce.
 // The old code only damped horizontal speed by a very small drag factor and
 // fabricated rolling spin; it never applied a friction impulse to the contact.
 if(m_ball.position.y<=93.15f+.5f&&bv.y<=0.0f){
  m_ball.position.y=93.15f;
  float impactSpeed=-bv.y;
  bool settled=impactSpeed<120.0f;
  float normalImpulse=BALL_MASS*(impactSpeed*(1.0f+BALL_RESTITUTION)+GRAVITY*dt);
  if(settled)bv.y=0.0f;
  else bv.y=impactSpeed*BALL_RESTITUTION;
  // Contact-point slip includes both translation and spin.
  RLVector3 slip(bv.x+BALL_RADIUS*m_ball.angularVelocity.z,0,
                 bv.z-BALL_RADIUS*m_ball.angularVelocity.x);
  float slipSpeed=Len(slip);
  if(slipSpeed>.0001f){
   const float ballInertia=.4f*BALL_MASS*BALL_RADIUS*BALL_RADIUS;
   float effectiveMass=1.0f/BALL_MASS+BALL_RADIUS*BALL_RADIUS/ballInertia;
   float desired=slipSpeed/effectiveMass;
   float maxFriction=BALL_FRICTION*normalImpulse;
   float impulseSize=desired<maxFriction?desired:maxFriction;
   RLVector3 frictionImpulse=Mul(slip,-impulseSize/slipSpeed);
   bv=Add(bv,Mul(frictionImpulse,1.0f/BALL_MASS));
   RLVector3 contactArm(0,-BALL_RADIUS,0);
   m_ball.angularVelocity=Add(m_ball.angularVelocity,
      Mul(Cross(contactArm,frictionImpulse),1.0f/ballInertia));
   Limit(m_ball.angularVelocity,6.0f);
  }
  // Small rolling resistance remains after the no-slip rolling state is reached.
  float groundDrag=(float)exp(-BALL_ROLLING_DRAG*dt);
  bv.x*=groundDrag;bv.z*=groundDrag;
 }
 if(m_ball.position.y>WALL_TOP-BALL_RADIUS){m_ball.position.y=WALL_TOP-BALL_RADIUS;if(bv.y>0)bv.y=-bv.y*BALL_RESTITUTION;}SetVel(m_ball.position,m_ball.previousPosition,bv,dt);
}

struct BoostPadDef { float x,z,amount,cooldown,radius,y; };
static const BoostPadDef g_boostPads[34]={
 {0,-4240,.12f,4,144,70},{-1792,-4184,.12f,4,144,70},{1792,-4184,.12f,4,144,70},
 {-940,-3308,.12f,4,144,70},{940,-3308,.12f,4,144,70},{0,-2816,.12f,4,144,70},
 {-3584,-2484,.12f,4,144,70},{3584,-2484,.12f,4,144,70},{-1788,-2300,.12f,4,144,70},{1788,-2300,.12f,4,144,70},
 {-2048,-1036,.12f,4,144,70},{0,-1024,.12f,4,144,70},{2048,-1036,.12f,4,144,70},
 {-1024,0,.12f,4,144,70},{1024,0,.12f,4,144,70},
 {-2048,1036,.12f,4,144,70},{0,1024,.12f,4,144,70},{2048,1036,.12f,4,144,70},
 {-1788,2300,.12f,4,144,70},{1788,2300,.12f,4,144,70},{-3584,2484,.12f,4,144,70},{3584,2484,.12f,4,144,70},
 {0,2816,.12f,4,144,70},{-940,3308,.12f,4,144,70},{940,3308,.12f,4,144,70},
 {-1792,4184,.12f,4,144,70},{1792,4184,.12f,4,144,70},{0,4240,.12f,4,144,70},
 {-3584,0,1.0f,10,208,73},{3584,0,1.0f,10,208,73},
 {-3072,4096,1.0f,10,208,73},{3072,4096,1.0f,10,208,73},
 {-3072,-4096,1.0f,10,208,73},{3072,-4096,1.0f,10,208,73}
};
void Physics::UpdateBoostPads(float dt){
 for(int i=0;i<34;++i){
  if(m_boostPadCooldown[i]>0)m_boostPadCooldown[i]=Clamp(m_boostPadCooldown[i]-dt,0,20);
  if(m_boostPadCooldown[i]>0)continue;
  const BoostPadDef&p=g_boostPads[i];
  float dx=m_car.position.x-p.x,dz=m_car.position.z-p.z,dy=m_car.position.y-p.y;
  if(dx*dx+dz*dz<p.radius*p.radius&&Abs(dy)<120){
   m_car.boostAmount=Clamp(m_car.boostAmount+p.amount,0,1);
   m_boostPadCooldown[i]=p.cooldown;
  }
 }
}
void Physics::ResolveCarBall(float dt){
 RLVector3 delta=Sub(m_ball.position,m_car.position);
 float x=Dot(delta,m_car.right);
 float y=Dot(delta,m_car.up)-HITBOX_OFFSET_UP;
 float z=Dot(delta,m_car.forward)-HITBOX_OFFSET_FORWARD;
 float qx=Clamp(x,-HW,HW),qy=Clamp(y,-HH,HH),qz=Clamp(z,-HL,HL);
 RLVector3 d=Add(Add(Mul(m_car.right,x-qx),Mul(m_car.up,y-qy)),Mul(m_car.forward,z-qz));
 float len=Len(d);if(len>=BALL_RADIUS)return;
 RLVector3 n;
 if(len>.001f)n=Mul(d,1/len);else{RLVector3 centerDelta=Sub(m_ball.position,m_car.position);n=Len(centerDelta)>.001f?Norm(centerDelta):m_car.forward;}
 RLVector3 cv=Vel(m_car.position,m_car.previousPosition,dt),bv=Vel(m_ball.position,m_ball.previousPosition,dt);
 // Correct overlap without turning positional correction into artificial velocity.
 m_ball.position=Add(m_ball.position,Mul(n,BALL_RADIUS-len+.02f));
 RLVector3 carArm=Add(Add(Mul(m_car.right,qx),Mul(m_car.up,qy+HITBOX_OFFSET_UP)),Mul(m_car.forward,qz+HITBOX_OFFSET_FORWARD));
 RLVector3 ballArm=Mul(n,-BALL_RADIUS);
 RLVector3 carOmega=Add(Add(Mul(m_car.right,m_car.angularVelocity.x),Mul(m_car.up,m_car.angularVelocity.y)),Mul(m_car.forward,m_car.angularVelocity.z));
 RLVector3 ballSurfaceVelocity=Add(bv,Cross(m_ball.angularVelocity,ballArm));
 RLVector3 carSurfaceVelocity=Add(cv,Cross(carOmega,carArm));
 // Resolve the normal impulse from velocity at the actual contact point.
 RLVector3 relativeContactVelocity=Sub(ballSurfaceVelocity,carSurfaceVelocity);
 float closing=Dot(relativeContactVelocity,n);
 float ix=CAR_MASS*(120.507f*120.507f+38.6591f*38.6591f)/12.0f;
 float iy=CAR_MASS*(120.507f*120.507f+86.6994f*86.6994f)/12.0f;
 float iz=CAR_MASS*(86.6994f*86.6994f+38.6591f*38.6591f)/12.0f;
 if(closing<-.01f){
  RLVector3 nTorque=Cross(carArm,n);
  RLVector3 nAng=Add(Add(Mul(m_car.right,Dot(nTorque,m_car.right)/ix),Mul(m_car.up,Dot(nTorque,m_car.up)/iy)),Mul(m_car.forward,Dot(nTorque,m_car.forward)/iz));
  float rotationalMass=Dot(Cross(nAng,carArm),n);
  float invMass=1/CAR_MASS+1/BALL_MASS+rotationalMass;
  // A non-restitution contact impulse handles the immediate rigid-body response.
  // Rocket League then applies a separate, speed-dependent "extra hit" velocity.
  float j=-(1+CARBALL_RESTITUTION)*closing/invMass;
  j=Clamp(j,0.0f,Abs(closing)*BALL_MASS*1.25f);
  RLVector3 tangent=Sub(relativeContactVelocity,Mul(n,closing));
  RLVector3 impulse=Mul(n,j);cv=Sub(cv,Mul(impulse,1/CAR_MASS));bv=Add(bv,Mul(impulse,1/BALL_MASS));
  RLVector3 carTorque=Cross(carArm,Mul(impulse,-1.0f));
  m_car.angularVelocity.x+=Dot(carTorque,m_car.right)/ix;
  m_car.angularVelocity.y+=Dot(carTorque,m_car.up)/iy;
  m_car.angularVelocity.z+=Dot(carTorque,m_car.forward)/iz;
  Limit(m_car.angularVelocity,5.5f);
  m_ball.angularVelocity=Add(m_ball.angularVelocity,Mul(Cross(ballArm,impulse),1.0f/(.4f*BALL_MASS*BALL_RADIUS*BALL_RADIUS)));
  float tl=Len(tangent);
  if(tl>.001f){
   RLVector3 tn=Mul(tangent,1/tl),tTorque=Cross(carArm,tn);RLVector3 tAng=Add(Add(Mul(m_car.right,Dot(tTorque,m_car.right)/ix),Mul(m_car.up,Dot(tTorque,m_car.up)/iy)),Mul(m_car.forward,Dot(tTorque,m_car.forward)/iz));float tangentInvMass=1/CAR_MASS+1/BALL_MASS+Dot(Cross(tAng,carArm),tn)+1/(.4f*BALL_MASS);float jt=Clamp(-tl/tangentInvMass,-j*CARBALL_FRICTION,j*CARBALL_FRICTION);
   RLVector3 frictionImpulse=Mul(tn,jt);cv=Sub(cv,Mul(frictionImpulse,1/CAR_MASS));bv=Add(bv,Mul(frictionImpulse,1/BALL_MASS));
   RLVector3 carFrictionTorque=Cross(carArm,Mul(frictionImpulse,-1.0f));
   m_car.angularVelocity.x+=Dot(carFrictionTorque,m_car.right)/ix;
   m_car.angularVelocity.y+=Dot(carFrictionTorque,m_car.up)/iy;
   m_car.angularVelocity.z+=Dot(carFrictionTorque,m_car.forward)/iz;
   m_ball.angularVelocity=Add(m_ball.angularVelocity,Mul(Cross(ballArm,frictionImpulse),1.0f/(.4f*BALL_MASS*BALL_RADIUS*BALL_RADIUS)));Limit(m_ball.angularVelocity,6.0f);
  }
  // RocketSim's extra-hit model: one additional velocity impulse per contact
  // window, scaled by relative car/ball speed and a piecewise hit-strength curve.
  if((int)m_tickCount-m_lastBallHitTick>1){
   RLVector3 relPos=Sub(m_ball.position,m_car.position);
   RLVector3 relVel=Sub(bv,cv);
   float relSpeed=Len(relVel);
   if(relSpeed>.01f){
    static const float hitSpeed[4]={0.0f,500.0f,2300.0f,4600.0f};
    static const float hitScale[4]={.65f,.65f,.55f,.30f};
    RLVector3 hitDir=Norm(RLVector3(relPos.x,relPos.y*.35f,relPos.z));
    RLVector3 forwardAdjustment=Mul(m_car.forward,Dot(hitDir,m_car.forward)*.35f);
    hitDir=Norm(Sub(hitDir,forwardAdjustment));
    float strength=Curve(relSpeed,hitSpeed,hitScale,4);
    bv=Add(bv,Mul(hitDir,relSpeed*strength));
    m_lastBallHitTick=(int)m_tickCount;
   }
  }
 }
 Limit(bv,BALL_MAX_SPEED);
 SetVel(m_car.position,m_car.previousPosition,cv,dt);
 // Apply the ball speed limit after contact impulses as well as during flight.
 // Previously a collision could exceed the limit for one frame, then the next
 // integration step snapped it to 6000 uu/s, making hits look nearly identical.
 Limit(bv,BALL_MAX_SPEED);
 SetVel(m_ball.position,m_ball.previousPosition,bv,dt);
}
