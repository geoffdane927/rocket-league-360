#include "Graphics/Graphics.h"
#include "Physics/Physics.h"
#include "World/Arena.h"
#include <math.h>
#include <stdio.h>

static const float FIXED_DT=1.0f/120.0f,PI=3.14159265358979323846f;
enum ScreenState { SCREEN_MENU,SCREEN_CONTROLS,SCREEN_PRACTICE,SCREEN_PAUSE };
static float Dead(float v){if(v>-.12f&&v<.12f)return 0;return v>0?(v-.12f)/.88f:(v+.12f)/.88f;}
static bool Pressed(const XINPUT_STATE&now,const XINPUT_STATE&old,WORD button){return (now.Gamepad.wButtons&button)!=0&&(old.Gamepad.wButtons&button)==0;}
static CarInput ReadController(const XINPUT_STATE&s)
{
 CarInput i;const XINPUT_GAMEPAD&p=s.Gamepad;
 i.throttle=(float)p.bRightTrigger/255.0f-(float)p.bLeftTrigger/255.0f;
 float x=Dead((float)p.sThumbLX/32767.0f),y=Dead((float)p.sThumbLY/32767.0f);
 i.steer=x;i.pitch=-y;
 i.yaw=(p.wButtons&XINPUT_GAMEPAD_LEFT_SHOULDER)?0:x;
 i.roll=(p.wButtons&XINPUT_GAMEPAD_LEFT_SHOULDER)?-x:0;
 i.boost=(p.wButtons&XINPUT_GAMEPAD_B)!=0;
 i.jump=(p.wButtons&XINPUT_GAMEPAD_A)!=0;
 i.handbrake=(p.wButtons&XINPUT_GAMEPAD_X)!=0||(p.wButtons&XINPUT_GAMEPAD_LEFT_SHOULDER)!=0;
 return i;
}
static D3DXVECTOR3 V(const RLVector3&v){return D3DXVECTOR3(v.x,v.y,v.z);}
static void DrawWorld(Graphics&g,Arena&arena,const Physics&physics,ScreenState screen,bool ballCam,float cameraYaw,float cameraPitch)
{
 const CarBody&c=physics.GetCar();const BallBody&b=physics.GetBall();
 D3DXVECTOR3 f=V(c.forward),u=V(c.up),r=V(c.right),eye,target;
 if(screen==SCREEN_MENU||screen==SCREEN_CONTROLS){
  eye=D3DXVECTOR3(0,1450,-9400);target=D3DXVECTOR3(0,350,0);u=D3DXVECTOR3(0,1,0);
 }else{
  // Camera orientation is world-upright: car roll and wall-riding do not roll the view.
  const D3DXVECTOR3 worldUp(0,1,0);
  D3DXVECTOR3 heading(f.x,0,f.z);
  if(D3DXVec3LengthSq(&heading)<0.0001f)heading=D3DXVECTOR3(0,0,1);
  D3DXVec3Normalize(&heading,&heading);
  D3DXVECTOR3 flatRight(heading.z,0,-heading.x);
  float cy=(float)cos(cameraYaw),sy=(float)sin(cameraYaw);
  D3DXVECTOR3 camForward(heading.x*cy+flatRight.x*sy,0,heading.z*cy+flatRight.z*sy);
  D3DXVec3Normalize(&camForward,&camForward);
  const float cameraHeight=155.0f+cameraPitch*150.0f;
  // Keep the camera attached to the car's actual center, not a second point behind it.
  eye=D3DXVECTOR3(c.position.x-camForward.x*330.0f,
                  c.position.y+cameraHeight,
                  c.position.z-camForward.z*330.0f);
  if(ballCam){
   target=V(b.position);
   // Aim from the car toward the ball while keeping the camera's roll fixed.
  }else{
   target=D3DXVECTOR3(c.position.x+camForward.x*150.0f,
                      c.position.y+cameraPitch*120.0f,
                      c.position.z+camForward.z*150.0f);
  }
  u=worldUp;
 }
 g.SetCamera(eye,target,u,PI*.48f,1,18000);
 g.BeginFrame(D3DCOLOR_XRGB(105,165,210));arena.Draw(g,physics);
 D3DXVECTOR3 hitCenter(c.position.x+f.x*13.8757f+u.x*20.755f,c.position.y+f.y*13.8757f+u.y*20.755f,c.position.z+f.z*13.8757f+u.z*20.755f);
 g.DrawCubeBasis(hitCenter.x,hitCenter.y,hitCenter.z,86.6994f,38.6591f,120.507f,r,u,f,D3DCOLOR_XRGB(35,115,245));
 g.DrawSphere(b.position.x,b.position.y,b.position.z,91.25f,D3DCOLOR_XRGB(238,238,238));
}
static void DrawMenu(Graphics&g,int selected)
{
 const D3DCOLOR white=D3DCOLOR_XRGB(240,245,250),gold=D3DCOLOR_XRGB(255,190,55);
 g.DrawRect(330,125,620,470,D3DCOLOR_ARGB(225,5,12,24));
 g.DrawRect(330,125,620,7,D3DCOLOR_XRGB(255,125,35));
 g.DrawText("ROCKET LEAGUE 360",420,185,5,white);
 g.DrawText("PRACTICE MODE",500,260,2,gold);
 const char*items[3]={"PRACTICE","CONTROLS","QUIT"};
 for(int n=0;n<3;++n){int y=340+n*65;if(n==selected)g.DrawRect(475,y-12,330,48,D3DCOLOR_ARGB(210,35,70,105));g.DrawText(items[n],520,y,4,n==selected?gold:white);}
 g.DrawText("A SELECT    D-PAD / STICK MOVE",390,535,2,white);
}
static void DrawControls(Graphics&g)
{
 const D3DCOLOR white=D3DCOLOR_XRGB(240,245,250),gold=D3DCOLOR_XRGB(255,190,55);
 g.DrawRect(240,75,800,570,D3DCOLOR_ARGB(230,5,12,24));
 g.DrawText("CONTROLS",500,125,5,gold);
 const char*lines[9]={"RT THROTTLE","LT BRAKE / REVERSE","LEFT STICK STEER / AIR PITCH / YAW","B BOOST","A JUMP / DOUBLE JUMP / DODGE","LB AIR ROLL / POWERSLIDE","X POWERSLIDE","Y TOGGLE BALL CAM","RIGHT STICK CAMERA LOOK"};
 for(int n=0;n<9;++n)g.DrawText(lines[n],330,195+n*39,2,white);
 g.DrawText("B BACK TO MAIN MENU",390,590,2,gold);
}
static void DrawPause(Graphics&g,int selected)
{
 const D3DCOLOR white=D3DCOLOR_XRGB(240,245,250),gold=D3DCOLOR_XRGB(255,190,55);
 g.DrawRect(360,175,560,370,D3DCOLOR_ARGB(230,5,12,24));
 g.DrawText("PAUSED",525,215,5,gold);
 const char*items[3]={"RESUME","RESTART PRACTICE","MAIN MENU"};
 for(int n=0;n<3;++n){int y=320+n*62;if(n==selected)g.DrawRect(435,y-10,410,46,D3DCOLOR_ARGB(210,35,70,105));g.DrawText(items[n],465,y,3,n==selected?gold:white);}
 g.DrawText("A SELECT   B RESUME",440,515,2,white);
}
int main()
{
 Graphics graphics;if(!graphics.Initialize())return -1;
 Physics physics;Arena arena;ScreenState screen=SCREEN_MENU;int selection=0;bool ballCam=true;float cameraYaw=0,cameraPitch=0;
 DWORD last=GetTickCount();float accumulator=0;XINPUT_STATE previous;ZeroMemory(&previous,sizeof(previous));
 for(;;){
  DWORD now=GetTickCount();float elapsed=(float)(now-last)*.001f;last=now;if(elapsed>.1f)elapsed=.1f;
  XINPUT_STATE state;ZeroMemory(&state,sizeof(state));XInputGetState(0,&state);
  float menuStick=Dead((float)state.Gamepad.sThumbLY/32767.0f),oldMenuStick=Dead((float)previous.Gamepad.sThumbLY/32767.0f);
  bool up=Pressed(state,previous,XINPUT_GAMEPAD_DPAD_UP)||(menuStick>.55f&&oldMenuStick<=.55f);
  bool down=Pressed(state,previous,XINPUT_GAMEPAD_DPAD_DOWN)||(menuStick<-.55f&&oldMenuStick>=-.55f);
  bool accept=Pressed(state,previous,XINPUT_GAMEPAD_A);
  bool back=Pressed(state,previous,XINPUT_GAMEPAD_B);
  bool start=Pressed(state,previous,XINPUT_GAMEPAD_START);
  bool toggleBallCam=Pressed(state,previous,XINPUT_GAMEPAD_Y);bool enteredPractice=false;
  if(screen==SCREEN_MENU){
   if(up)selection=(selection+2)%3;if(down)selection=(selection+1)%3;
   if(accept){if(selection==0){physics.Reset();screen=SCREEN_PRACTICE;accumulator=0;enteredPractice=true;}else if(selection==1){screen=SCREEN_CONTROLS;}else{graphics.Shutdown();return 0;}}
  }else if(screen==SCREEN_CONTROLS){if(back||start){screen=SCREEN_MENU;selection=0;}}
  else if(screen==SCREEN_PRACTICE){if(start){screen=SCREEN_PAUSE;selection=0;accumulator=0;}}
  else if(screen==SCREEN_PAUSE){
   if(up)selection=(selection+2)%3;if(down)selection=(selection+1)%3;
   if(back||start){screen=SCREEN_PRACTICE;accumulator=0;enteredPractice=true;}
   else if(accept){if(selection==0){screen=SCREEN_PRACTICE;accumulator=0;enteredPractice=true;}else if(selection==1){physics.Reset();screen=SCREEN_PRACTICE;accumulator=0;enteredPractice=true;}else{physics.Reset();screen=SCREEN_MENU;selection=0;accumulator=0;}}
  }
  if(screen==SCREEN_PRACTICE&&!enteredPractice){
   if(toggleBallCam)ballCam=!ballCam;
   float rx=Dead((float)state.Gamepad.sThumbRX/32767.0f),ry=Dead((float)state.Gamepad.sThumbRY/32767.0f);
   if(rx!=0)cameraYaw+=rx*elapsed*1.8f;else cameraYaw*=(float)exp(-2.5f*elapsed);
   if(ry!=0)cameraPitch+=ry*elapsed*1.3f;else cameraPitch*=(float)exp(-2.5f*elapsed);
   if(cameraYaw>1.5f)cameraYaw=1.5f;if(cameraYaw< -1.5f)cameraYaw=-1.5f;
   if(cameraPitch>.8f)cameraPitch=.8f;if(cameraPitch<-.8f)cameraPitch=-.8f;
   accumulator+=elapsed;CarInput input=ReadController(state);
   while(accumulator>=FIXED_DT){physics.Step(FIXED_DT,input);accumulator-=FIXED_DT;}
  }
  DrawWorld(graphics,arena,physics,screen,ballCam,cameraYaw,cameraPitch);
  if(screen==SCREEN_MENU)DrawMenu(graphics,selection);
  else if(screen==SCREEN_CONTROLS)DrawControls(graphics);
  else if(screen==SCREEN_PAUSE)DrawPause(graphics,selection);
  else{
   char score[32];sprintf(score,"GOALS: %d",physics.GetGoalCount());
   graphics.DrawRect(18,16,190,48,D3DCOLOR_ARGB(170,5,12,24));
   graphics.DrawText(score,32,28,3,D3DCOLOR_XRGB(255,225,130));
   char boostText[32];int boostValue=(int)(physics.GetCar().boostAmount*100.0f+0.5f);sprintf(boostText,"BOOST: %d",boostValue);
   graphics.DrawRect(18,72,190,48,D3DCOLOR_ARGB(170,5,12,24));
   graphics.DrawText(boostText,32,80,2,D3DCOLOR_XRGB(255,205,80));
   graphics.DrawRect(32,104,160,8,D3DCOLOR_XRGB(55,62,72));
   graphics.DrawRect(32,104,160.0f*physics.GetCar().boostAmount,8,D3DCOLOR_XRGB(255,165,35));
   graphics.DrawText("START PAUSE",1040,28,2,D3DCOLOR_XRGB(245,245,245));
   graphics.DrawText(ballCam?"BALL CAM":"CAR CAM",1040,58,2,D3DCOLOR_XRGB(245,245,245));
   if(physics.GetGoalPause()>0){graphics.DrawRect(430,275,420,100,D3DCOLOR_ARGB(220,5,12,24));graphics.DrawText("GOAL!",550,305,6,D3DCOLOR_XRGB(255,195,55));}
  }
  graphics.EndFrame();previous=state;Sleep(1);
 }
 graphics.Shutdown();return 0;
}
