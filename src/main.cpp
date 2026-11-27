#include "Graphics/Graphics.h"
#include "Physics/Physics.h"
#include "World/Arena.h"
#include <math.h>
#include <xinput.h>

static const float FIXED_DT=1.0f/120.0f;
static const float PI=3.14159265358979323846f;

static CarInput ReadController()
{
    CarInput input;
    XINPUT_STATE state; ZeroMemory(&state,sizeof(state));
    if(XInputGetState(0,&state)!=ERROR_SUCCESS)return input;
    const XINPUT_GAMEPAD& pad=state.Gamepad;
    input.throttle=(float)pad.bRightTrigger/255.0f-(float)pad.bLeftTrigger/255.0f;
    float stick=(float)pad.sThumbLX/32767.0f;
    if(stick>-0.12f&&stick<0.12f)stick=0;
    else if(stick>0)stick=(stick-0.12f)/0.88f;
    else stick=(stick+0.12f)/0.88f;
    input.steer=-stick;
    input.boost=(pad.wButtons&XINPUT_GAMEPAD_B)!=0;
    input.jump=(pad.wButtons&XINPUT_GAMEPAD_A)!=0;
    input.handbrake=(pad.wButtons&XINPUT_GAMEPAD_X)!=0;
    return input;
}

int main()
{
    Graphics graphics;if(!graphics.Initialize())return -1;
    Physics physics;Arena arena;
    DWORD last=GetTickCount();float accumulator=0;
    for(;;)
    {
        DWORD now=GetTickCount();float elapsed=(float)(now-last)*0.001f;last=now;
        if(elapsed>0.1f)elapsed=0.1f;accumulator+=elapsed;
        CarInput input=ReadController();
        while(accumulator>=FIXED_DT){physics.Step(FIXED_DT,input);accumulator-=FIXED_DT;}

        const CarBody& car=physics.GetCar();const BallBody& ball=physics.GetBall();
        float fx=(float)sin(car.yaw),fz=(float)cos(car.yaw);
        D3DXVECTOR3 eye(car.position.x-fx*300.0f,car.position.y+145.0f,car.position.z-fz*300.0f);
        D3DXVECTOR3 target(car.position.x+fx*80.0f,car.position.y+8.0f,car.position.z+fz*80.0f);
        graphics.SetCamera(eye,target,PI*0.48f,1.0f,18000.0f);
        graphics.BeginFrame(D3DCOLOR_XRGB(105,165,210));
        arena.Draw(graphics);
        graphics.DrawCubeYaw(car.position.x,car.position.y,car.position.z,
            84.20f,36.16f,118.01f,car.yaw,D3DCOLOR_XRGB(35,115,245));
        graphics.DrawSphere(ball.position.x,ball.position.y,ball.position.z,
            91.25f,D3DCOLOR_XRGB(238,238,238));
        graphics.EndFrame();Sleep(1);
    }
    graphics.Shutdown();return 0;
}
