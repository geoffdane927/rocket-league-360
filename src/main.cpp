#include "Graphics/Graphics.h"
#include "Physics/Physics.h"
#include "World/Arena.h"
#include <math.h>
#include <xinput.h>
static const float FIXED_DT=1.0f/120.0f,PI=3.14159265358979323846f;
static float Dead(float v){if(v>-.12f&&v<.12f)return 0;return v>0?(v-.12f)/.88f:(v+.12f)/.88f;}
static CarInput ReadController(){CarInput i;XINPUT_STATE s;ZeroMemory(&s,sizeof(s));if(XInputGetState(0,&s)!=ERROR_SUCCESS)return i;const XINPUT_GAMEPAD&p=s.Gamepad;i.throttle=(float)p.bRightTrigger/255-(float)p.bLeftTrigger/255;float x=Dead((float)p.sThumbLX/32767),y=Dead((float)p.sThumbLY/32767);i.steer=x;i.pitch=-y;i.yaw=(p.wButtons&XINPUT_GAMEPAD_LEFT_SHOULDER)?0:x;i.roll=(p.wButtons&XINPUT_GAMEPAD_LEFT_SHOULDER)?-x:0;i.boost=(p.wButtons&XINPUT_GAMEPAD_B)!=0;i.jump=(p.wButtons&XINPUT_GAMEPAD_A)!=0;i.handbrake=(p.wButtons&XINPUT_GAMEPAD_X)!=0;return i;}
static D3DXVECTOR3 V(const RLVector3&v){return D3DXVECTOR3(v.x,v.y,v.z);}
int main(){Graphics graphics;if(!graphics.Initialize())return -1;Physics physics;Arena arena;DWORD last=GetTickCount();float acc=0;for(;;){DWORD now=GetTickCount();float elapsed=(float)(now-last)*.001f;last=now;if(elapsed>.1f)elapsed=.1f;acc+=elapsed;CarInput input=ReadController();while(acc>=FIXED_DT){physics.Step(FIXED_DT,input);acc-=FIXED_DT;}const CarBody&c=physics.GetCar();const BallBody&b=physics.GetBall();D3DXVECTOR3 f=V(c.forward),u=V(c.up),r=V(c.right);D3DXVECTOR3 eye(c.position.x-f.x*330+u.x*155,c.position.y-f.y*330+u.y*155,c.position.z-f.z*330+u.z*155);D3DXVECTOR3 target(c.position.x+f.x*150,c.position.y+f.y*150,c.position.z+f.z*150);graphics.SetCamera(eye,target,u,PI*.48f,1,18000);graphics.BeginFrame(D3DCOLOR_XRGB(105,165,210));arena.Draw(graphics);graphics.DrawCubeBasis(c.position.x,c.position.y,c.position.z,84.20f,36.16f,118.01f,r,u,f,D3DCOLOR_XRGB(35,115,245));graphics.DrawSphere(b.position.x,b.position.y,b.position.z,91.25f,D3DCOLOR_XRGB(238,238,238));graphics.EndFrame();Sleep(1);}graphics.Shutdown();return 0;}
