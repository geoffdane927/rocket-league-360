#include "Arena.h"
static const float HW=4096.0f, HL=5120.0f, WH=2048.0f, WT=90.0f;
static const float GHW=893.0f, GH=642.0f, GD=880.0f;
void Arena::Draw(Graphics&g,const Physics&physics) const
{
    const D3DCOLOR turf=D3DCOLOR_XRGB(30,105,63);
    const D3DCOLOR wall=D3DCOLOR_XRGB(38,55,78);
    const D3DCOLOR line=D3DCOLOR_XRGB(215,222,225);
    const D3DCOLOR blue=D3DCOLOR_XRGB(35,105,235);
    const D3DCOLOR orange=D3DCOLOR_XRGB(235,105,35);
    g.DrawFloor(HW,HL,turf);

    // Simplified painted field markings.
    g.DrawCube(0,2,0,HW*2,2,5,line);
    g.DrawCube(0,2,0,8,2,500,line);
    g.DrawCube(0,2,0,700,2,8,line);
    g.DrawCube(-HW+8,2,0,16,2,HL*2,line);
    g.DrawCube(HW-8,2,0,16,2,HL*2,line);
    g.DrawCube(-HW,2,-HL+8,HW*2,2,16,line);
    g.DrawCube(-HW,2,HL-8,HW*2,2,16,line);


    // Soccar boost-pad positions from RocketSim's standard arena layout.
    static const float pads[34][2]={
      {0,-4240},{-1792,-4184},{1792,-4184},{-940,-3308},{940,-3308},{0,-2816},
      {-3584,-2484},{3584,-2484},{-1788,-2300},{1788,-2300},{-2048,-1036},{0,-1024},{2048,-1036},
      {-1024,0},{1024,0},{-2048,1036},{0,1024},{2048,1036},{-1788,2300},{1788,2300},
      {-3584,2484},{3584,2484},{0,2816},{-940,3308},{940,3308},{-1792,4184},{1792,4184},{0,4240},
      {-3584,0},{3584,0},{-3072,4096},{3072,4096},{-3072,-4096},{3072,-4096}
    };
    for(int i=0;i<34;++i){
        bool big=i>=28;
        D3DCOLOR padColor=physics.IsBoostPadActive(i)?D3DCOLOR_XRGB(255,185,35):D3DCOLOR_XRGB(75,78,72);
        float size=big?116.0f:76.0f;
        g.DrawCube(pads[i][0],5.0f,pads[i][1],size,10.0f,size,padColor);
    }

    // Side walls and their top trim.
    g.DrawCube(-HW-WT*0.5f,WH*0.5f,0,WT,WH,HL*2,wall);
    g.DrawCube(HW+WT*0.5f,WH*0.5f,0,WT,WH,HL*2,wall);
    g.DrawCube(-HW,WH,0,HW*2,30,HL*2,line);

    // End walls leave a goal-sized opening in the middle.
    float side=HW-GHW;
    g.DrawCube(-GHW-side*0.5f,WH*0.5f,HL,side,WH,WT,blue);
    g.DrawCube( GHW+side*0.5f,WH*0.5f,HL,side,WH,WT,blue);
    g.DrawCube(0,GH+(WH-GH)*0.5f,HL,GHW*2,WH-GH,WT,blue);
    g.DrawCube(-GHW-side*0.5f,WH*0.5f,-HL,side,WH,WT,orange);
    g.DrawCube( GHW+side*0.5f,WH*0.5f,-HL,side,WH,WT,orange);
    g.DrawCube(0,GH+(WH-GH)*0.5f,-HL,GHW*2,WH-GH,WT,orange);

    // Recessed goal tunnels, coloured to distinguish the two ends.
    g.DrawCube(-GHW,GH*0.5f,HL+GD*0.5f,WT,GH,GD,blue);
    g.DrawCube( GHW,GH*0.5f,HL+GD*0.5f,WT,GH,GD,blue);
    g.DrawCube(0,GH,HL+GD*0.5f,GHW*2,WT,GD,blue);
    g.DrawCube(0,GH*0.5f,HL+GD,GHW*2,GH,WT,blue);
    g.DrawCube(-GHW,GH*0.5f,-HL-GD*0.5f,WT,GH,GD,orange);
    g.DrawCube( GHW,GH*0.5f,-HL-GD*0.5f,WT,GH,GD,orange);
    g.DrawCube(0,GH,-HL-GD*0.5f,GHW*2,WT,GD,orange);
    g.DrawCube(0,GH*0.5f,-HL-GD,GHW*2,GH,WT,orange);
}
