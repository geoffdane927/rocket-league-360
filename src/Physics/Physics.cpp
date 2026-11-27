#include "Physics.h"
#include <math.h>
static const float PI=3.14159265358979323846f,GRAVITY=650,CAR_MASS=180,BALL_MASS=30,BALL_RADIUS=91.25f;
static const float HL=59.005f,HW=42.10f,HH=18.08f,FIELD_X=4096,FIELD_Z=5120,WALL_TOP=2048,GOAL_W=893,GOAL_H=642,GOAL_D=880;
static const float CAR_MAX_SPEED=2300,BALL_MAX_SPEED=6000,BOOST_USE=.333f,BOOST_GROUND=991.6667f,BOOST_AIR=1058.3333f,DRIVE_TORQUE=288000,BRAKE_TORQUE=10500,JUMP_IMPULSE=52500,JUMP_FORCE=262500,BALL_RESTITUTION=.60f;\nstatic const float COAST_DECEL=525.0f,BRAKE_DECEL=3500.0f;
static float Clamp(float x,float a,float b){return x<a?a:(x>b?b:x);} static float Abs(float x){return (float)fabs(x);} static float Dot(const RLVector3&a,const RLVector3&b){return a.x*b.x+a.y*b.y+a.z*b.z;} static float Len(const RLVector3&v){return (float)sqrt(Dot(v,v));}
static RLVector3 Add(const RLVector3&a,const RLVector3&b){return RLVector3(a.x+b.x,a.y+b.y,a.z+b.z);} static RLVector3 Sub(const RLVector3&a,const RLVector3&b){return RLVector3(a.x-b.x,a.y-b.y,a.z-b.z);} static RLVector3 Mul(const RLVector3&v,float s){return RLVector3(v.x*s,v.y*s,v.z*s);} static RLVector3 Cross(const RLVector3&a,const RLVector3&b){return RLVector3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);} static RLVector3 Norm(const RLVector3&v){float l=Len(v);return l>.0001f?Mul(v,1/l):RLVector3(0,1,0);}
static RLVector3 Vel(const RLVector3&p,const RLVector3&o,float dt){return Mul(Sub(p,o),1/dt);} static void SetVel(RLVector3&p,RLVector3&o,const RLVector3&v,float dt){o=Sub(p,Mul(v,dt));} static void Limit(RLVector3&v,float cap){float s=Len(v);if(s>cap)v=Mul(v,cap/s);} static float Lerp(float a,float b,float t){return a+(b-a)*t;}
static float Curve(float x,const float*xs,const float*ys,int n){if(x<=xs[0])return ys[0];for(int i=1;i<n;++i)if(x<=xs[i])return Lerp(ys[i-1],ys[i],(x-xs[i-1])/(xs[i]-xs[i-1]));return ys[n-1];}
static RLVector3 Rotate(const RLVector3&v,const RLVector3&axis,float a){RLVector3 n=Norm(axis);float c=(float)cos(a),s=(float)sin(a);return Add(Add(Mul(v,c),Mul(Cross(n,v),s)),Mul(n,Dot(n,v)*(1-c)));}
static void RotateCar(CarBody&c,const RLVector3&axis,float a){c.forward=Norm(Rotate(c.forward,axis,a));c.up=Norm(Rotate(c.up,axis,a));c.right=Norm(Cross(c.up,c.forward));c.up=Norm(Cross(c.forward,c.right));}
static void AlignUp(CarBody&c,const RLVector3&normal,float dt){float d=Clamp(Dot(c.up,normal),-1,1),a=(float)acos(d);if(a>.0001f){RLVector3 axis=Cross(c.up,normal);if(Len(axis)<.001f)axis=c.right;RotateCar(c,axis,Clamp(a,0,5*dt));}}
static float Support(const CarBody&c,const RLVector3&n){return Abs(Dot(c.right,n))*HW+Abs(Dot(c.up,n))*HH+Abs(Dot(c.forward,n))*HL;}
CarBody::CarBody():boostAmount(.333f),jumpHoldTime(0),airTimeSinceJump(0),wallContactTime(0),grounded(true),jumpWasDown(false),hasJumped(false),hasDoubleJumped(false),hasFlipped(false),wallDriving(false){position=RLVector3(0,HH,-900);previousPosition=position;forward=RLVector3(0,0,1);right=RLVector3(1,0,0);up=RLVector3(0,1,0);angularVelocity=RLVector3(0,0,0);contactNormal=up;}
BallBody::BallBody(){position=RLVector3(0,93.15f,650);previousPosition=position;}
Physics::Physics(){Reset();} void Physics::Reset(){m_car=CarBody();m_ball=BallBody();} const CarBody&Physics::GetCar()const{return m_car;} const BallBody&Physics::GetBall()const{return m_ball;}
void Physics::Step(float dt,const CarInput&i){if(dt<=0||dt>.05f)return;IntegrateCar(dt,i);IntegrateBall(dt);ResolveArena(dt);ResolveCarBall(dt);}
void Physics::IntegrateCar(float dt,const CarInput&i){
 CarBody&c=m_car;RLVector3 v=Vel(c.position,c.previousPosition,dt);float fs=Dot(v,c.forward);bool edge=i.jump&&!c.jumpWasDown;
 if(c.grounded){
  static const float sx[6]={0,500,1000,1500,1750,3000},sy[6]={35,20,11,6.25f,5,2};float angle=Curve(Abs(fs),sx,sy,6)*PI/180;
  if(i.handbrake)angle=angle*.72f+.10f;
  float yawRate=Abs(fs)>1?(float)tan(angle)*fs/80*i.steer:0;RotateCar(c,c.up,yawRate*dt);
  fs=Dot(v,c.forward);float side=Dot(v,c.right);float grip=i.handbrake?.10f:.82f;
  v=Sub(v,Mul(c.right,side*(1-(float)pow(grip,dt*120))));
  static const float dx[3]={0,1400,1410},dy[3]={1,.1f,0};float drive=Curve(Abs(fs),dx,dy,3);
  float accel=(DRIVE_TORQUE/CAR_MASS/80)*drive*i.throttle;
  RLVector3 a=Mul(c.forward,accel);
  if(i.boost&&c.boostAmount>0){a=Add(a,Mul(c.forward,BOOST_GROUND));c.boostAmount=Clamp(c.boostAmount-BOOST_USE*dt,0,1);}
  RLVector3 gravity(0,-GRAVITY,0);gravity=Sub(gravity,Mul(c.contactNormal,Dot(gravity,c.contactNormal)));a=Add(a,gravity);
  a=Sub(a,Mul(c.contactNormal,Dot(a,c.contactNormal)));
  if(i.handbrake){float longGrip=Clamp(.9f*dt,0,1);v=Sub(v,Mul(c.forward,Dot(v,c.forward)*longGrip));}
  SetVel(c.position,c.previousPosition,v,dt);
  RLVector3 next=Add(c.position,Add(Sub(c.position,c.previousPosition),Mul(a,dt*dt)));c.previousPosition=c.position;c.position=next;
  v=Vel(c.position,c.previousPosition,dt);Limit(v,CAR_MAX_SPEED);SetVel(c.position,c.previousPosition,v,dt);
  c.wallContactTime+=dt;c.airTimeSinceJump=0;
  if(edge){v=Vel(c.position,c.previousPosition,dt);v=Add(v,Mul(c.up,JUMP_IMPULSE/CAR_MASS));SetVel(c.position,c.previousPosition,v,dt);c.grounded=false;c.hasJumped=true;c.hasDoubleJumped=false;c.hasFlipped=false;c.jumpHoldTime=0;c.airTimeSinceJump=0;}
 }else{
  c.airTimeSinceJump+=dt;RLVector3 a(0,-GRAVITY,0);
  if(i.boost&&c.boostAmount>0){a=Add(a,Mul(c.forward,BOOST_AIR));c.boostAmount=Clamp(c.boostAmount-BOOST_USE*dt,0,1);}
  if(i.jump&&c.jumpHoldTime<.2f&&c.hasJumped){a=Add(a,Mul(c.up,JUMP_FORCE/CAR_MASS));c.jumpHoldTime+=dt;}
  a=Add(a,Mul(c.forward,i.throttle*(12000.0f/CAR_MASS)));
  RLVector3 torque=Add(Add(Mul(c.right,i.pitch*130),Mul(c.up,i.yaw*95)),Mul(c.forward,i.roll*400));
  c.angularVelocity=Add(c.angularVelocity,Mul(torque,dt*.00095f));
  c.angularVelocity.x*=(float)exp(-30*dt*.025f);c.angularVelocity.y*=(float)exp(-20*dt*.025f);c.angularVelocity.z*=(float)exp(-50*dt*.025f);Limit(c.angularVelocity,5.5f);
  RotateCar(c,c.right,c.angularVelocity.x*dt);RotateCar(c,c.up,c.angularVelocity.y*dt);RotateCar(c,c.forward,c.angularVelocity.z*dt);
  RLVector3 next=Add(c.position,Add(Sub(c.position,c.previousPosition),Mul(a,dt*dt)));c.previousPosition=c.position;c.position=next;
  v=Vel(c.position,c.previousPosition,dt);Limit(v,CAR_MAX_SPEED);SetVel(c.position,c.previousPosition,v,dt);
  if(edge&&c.airTimeSinceJump<1.25f&&!c.hasDoubleJumped&&!c.hasFlipped){
   float mag=Abs(i.pitch)+Abs(i.yaw)+Abs(i.roll);
   if(mag<.5f){v=Vel(c.position,c.previousPosition,dt);v=Add(v,Mul(c.up,JUMP_IMPULSE/CAR_MASS));SetVel(c.position,c.previousPosition,v,dt);c.hasDoubleJumped=true;}
   else{RLVector3 dir=Norm(Add(Mul(c.forward,i.pitch),Mul(c.right,i.yaw)));v=Vel(c.position,c.previousPosition,dt);v=Add(v,Mul(dir,90000.0f/CAR_MASS));SetVel(c.position,c.previousPosition,v,dt);c.angularVelocity=Add(c.angularVelocity,Add(Mul(c.right,i.pitch*2.24f),Mul(c.up,i.yaw*2.6f)));c.hasFlipped=true;}
  }
 }
 c.jumpWasDown=i.jump;
}
void Physics::IntegrateBall(float dt){RLVector3 v=Vel(m_ball.position,m_ball.previousPosition,dt);v=Add(v,RLVector3(0,-GRAVITY*dt,0));v=Mul(v,(float)exp(-.03f*dt));Limit(v,BALL_MAX_SPEED);SetVel(m_ball.position,m_ball.previousPosition,v,dt);m_ball.position=Add(m_ball.position,Mul(v,dt));}
void Physics::ResolveArena(float dt){
 CarBody&c=m_car;RLVector3 cv=Vel(c.position,c.previousPosition,dt),n(0,1,0);float best=1e9f,plane=0,support=Support(c,n);int surface=0;float d=c.position.y-support;
 if(d>=-8&&d<best){best=d;n=RLVector3(0,1,0);plane=support;surface=1;}
 support=Support(c,RLVector3(0,-1,0));d=WALL_TOP-c.position.y-support;if(d>=-8&&d<best){best=d;n=RLVector3(0,-1,0);plane=WALL_TOP-support;surface=2;}
 support=Support(c,RLVector3(1,0,0));d=FIELD_X-c.position.x-support;if(d>=-8&&d<best){best=d;n=RLVector3(-1,0,0);plane=FIELD_X-support;surface=3;}
 d=FIELD_X+c.position.x-support;if(d>=-8&&d<best){best=d;n=RLVector3(1,0,0);plane=-FIELD_X+support;surface=4;}
 support=Support(c,RLVector3(0,0,1));d=FIELD_Z-c.position.z-support;if(d>=-8&&d<best){best=d;n=RLVector3(0,0,-1);plane=FIELD_Z-support;surface=5;}
 d=FIELD_Z+c.position.z-support;if(d>=-8&&d<best){best=d;n=RLVector3(0,0,1);plane=-FIELD_Z+support;surface=6;}
 bool goal=Abs(c.position.x)<GOAL_W-HW&&c.position.y<GOAL_H-HH;if((surface==5||surface==6)&&goal)best=1e9f;
 if(best<45&&best>-8&&Dot(c.up,n)>-.2f&&Dot(cv,n)<150.0f){c.position=Sub(c.position,Mul(n,best));AlignUp(c,n,dt);c.contactNormal=n;c.grounded=true;c.wallDriving=surface!=1;c.wallContactTime+=dt;float vn=Dot(cv,n);if(vn<0)cv=Sub(cv,Mul(n,vn));if(surface!=1)cv=Sub(cv,Mul(n,Clamp(1.5f*dt,0,.08f)));SetVel(c.position,c.previousPosition,cv,dt);}
 else{c.grounded=false;c.wallDriving=false;c.contactNormal=RLVector3(0,0,0);}
 RLVector3 bv=Vel(m_ball.position,m_ball.previousPosition,dt);float bx=FIELD_X-BALL_RADIUS;
 if(m_ball.position.x < -bx||m_ball.position.x>bx){m_ball.position.x=Clamp(m_ball.position.x,-bx,bx);bv.x=-bv.x*BALL_RESTITUTION;}
 bool bg=Abs(m_ball.position.x)<GOAL_W-BALL_RADIUS&&m_ball.position.y<GOAL_H-BALL_RADIUS;
 if(!bg&&(m_ball.position.z < -FIELD_Z+BALL_RADIUS||m_ball.position.z>FIELD_Z-BALL_RADIUS)){m_ball.position.z=Clamp(m_ball.position.z,-FIELD_Z+BALL_RADIUS,FIELD_Z-BALL_RADIUS);bv.z=-bv.z*BALL_RESTITUTION;}
 if(bg){float back=FIELD_Z+GOAL_D-BALL_RADIUS;if(m_ball.position.z < -back||m_ball.position.z>back){m_ball.position.z=Clamp(m_ball.position.z,-back,back);bv.z=-bv.z*BALL_RESTITUTION;}}
 if(m_ball.position.y<93.15f){m_ball.position.y=93.15f;if(bv.y<0)bv.y=-bv.y*.18f;if(Abs(bv.y)<25)bv.y=0;}
 if(m_ball.position.y>WALL_TOP-BALL_RADIUS){m_ball.position.y=WALL_TOP-BALL_RADIUS;if(bv.y>0)bv.y=-bv.y*BALL_RESTITUTION;}SetVel(m_ball.position,m_ball.previousPosition,bv,dt);
}
void Physics::ResolveCarBall(float dt){
 RLVector3 delta=Sub(m_ball.position,m_car.position);float x=Dot(delta,m_car.right),y=Dot(delta,m_car.up),z=Dot(delta,m_car.forward);
 float qx=Clamp(x,-HW,HW),qy=Clamp(y,-HH,HH),qz=Clamp(z,-HL,HL);
 RLVector3 d=Add(Add(Mul(m_car.right,x-qx),Mul(m_car.up,y-qy)),Mul(m_car.forward,z-qz));float len=Len(d);if(len>=BALL_RADIUS)return;
 RLVector3 n=len>.001f?Mul(d,1/len):m_car.up,cv=Vel(m_car.position,m_car.previousPosition,dt),bv=Vel(m_ball.position,m_ball.previousPosition,dt);
 float closing=Dot(Sub(bv,cv),n);m_ball.position=Add(m_ball.position,Mul(n,BALL_RADIUS-len+.02f));
 if(closing<0){float j=-(1+BALL_RESTITUTION)*closing/(1/CAR_MASS+1/BALL_MASS);cv=Sub(cv,Mul(n,j/CAR_MASS));bv=Add(bv,Mul(n,j/BALL_MASS));}
 SetVel(m_car.position,m_car.previousPosition,cv,dt);SetVel(m_ball.position,m_ball.previousPosition,bv,dt);
}
