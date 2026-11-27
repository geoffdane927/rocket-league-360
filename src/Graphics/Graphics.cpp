#include "Graphics.h"
#include <math.h>
struct LitVertex { float x,y,z; D3DCOLOR color; };
#define RL360_FVF (D3DFVF_XYZ|D3DFVF_DIFFUSE)
static const LitVertex g_cubeVertices[36]={
{-0.5f,-0.5f,-0.5f,0},{-0.5f,0.5f,-0.5f,0},{0.5f,0.5f,-0.5f,0},{-0.5f,-0.5f,-0.5f,0},{0.5f,0.5f,-0.5f,0},{0.5f,-0.5f,-0.5f,0},
{0.5f,-0.5f,0.5f,0},{0.5f,0.5f,0.5f,0},{-0.5f,0.5f,0.5f,0},{0.5f,-0.5f,0.5f,0},{-0.5f,0.5f,0.5f,0},{-0.5f,-0.5f,0.5f,0},
{-0.5f,-0.5f,0.5f,0},{-0.5f,0.5f,0.5f,0},{-0.5f,0.5f,-0.5f,0},{-0.5f,-0.5f,0.5f,0},{-0.5f,0.5f,-0.5f,0},{-0.5f,-0.5f,-0.5f,0},
{0.5f,-0.5f,-0.5f,0},{0.5f,0.5f,-0.5f,0},{0.5f,0.5f,0.5f,0},{0.5f,-0.5f,-0.5f,0},{0.5f,0.5f,0.5f,0},{0.5f,-0.5f,0.5f,0},
{-0.5f,0.5f,-0.5f,0},{-0.5f,0.5f,0.5f,0},{0.5f,0.5f,0.5f,0},{-0.5f,0.5f,-0.5f,0},{0.5f,0.5f,0.5f,0},{0.5f,0.5f,-0.5f,0},
{-0.5f,-0.5f,0.5f,0},{-0.5f,-0.5f,-0.5f,0},{0.5f,-0.5f,-0.5f,0},{-0.5f,-0.5f,0.5f,0},{0.5f,-0.5f,-0.5f,0},{0.5f,-0.5f,0.5f,0}};
Graphics::Graphics():m_d3d(0),m_device(0),m_sceneOpen(false){D3DXMatrixIdentity(&m_view);D3DXMatrixIdentity(&m_projection);}
Graphics::~Graphics(){Shutdown();}
bool Graphics::Initialize()
{
 if(m_device)return true;m_d3d=Direct3DCreate9(D3D_SDK_VERSION);if(!m_d3d)return false;
 D3DPRESENT_PARAMETERS pp;ZeroMemory(&pp,sizeof(pp));pp.BackBufferWidth=1280;pp.BackBufferHeight=720;pp.BackBufferFormat=D3DFMT_X8R8G8B8;pp.BackBufferCount=2;pp.MultiSampleType=D3DMULTISAMPLE_NONE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.hDeviceWindow=0;pp.Windowed=FALSE;pp.EnableAutoDepthStencil=TRUE;pp.AutoDepthStencilFormat=D3DFMT_D24S8;pp.FullScreen_RefreshRateInHz=60;pp.PresentationInterval=D3DPRESENT_INTERVAL_ONE;
 HRESULT hr=m_d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,0,D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&m_device);
 if(FAILED(hr)||!m_device){Shutdown();return false;}
 m_device->SetRenderState(D3DRS_LIGHTING,FALSE);m_device->SetRenderState(D3DRS_ZENABLE,D3DZB_TRUE);m_device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);m_device->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);m_device->SetRenderState(D3DRS_DITHERENABLE,TRUE);m_device->SetFVF(RL360_FVF);
 SetCamera(D3DXVECTOR3(0,110,-300),D3DXVECTOR3(0,18,0),D3DXVECTOR3(0,1,0),D3DX_PI*0.48f,1,18000);return true;
}
void Graphics::Shutdown(){if(m_sceneOpen&&m_device){m_device->EndScene();m_sceneOpen=false;}if(m_device){m_device->Release();m_device=0;}if(m_d3d){m_d3d->Release();m_d3d=0;}}
bool Graphics::IsReady()const{return m_device!=0;}
void Graphics::SetCamera(const D3DXVECTOR3&e,const D3DXVECTOR3&t,const D3DXVECTOR3&up,float f,float n,float z){D3DXVECTOR3 cameraUp=up;D3DXMatrixLookAtLH(&m_view,&e,&t,&cameraUp);D3DXMatrixPerspectiveFovLH(&m_projection,f,16.0f/9.0f,n,z);if(m_device){m_device->SetTransform(D3DTS_VIEW,&m_view);m_device->SetTransform(D3DTS_PROJECTION,&m_projection);}}
void Graphics::BeginFrame(D3DCOLOR c){if(!m_device)return;m_device->Clear(0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,c,1,0);if(SUCCEEDED(m_device->BeginScene())){m_sceneOpen=true;m_device->SetTransform(D3DTS_VIEW,&m_view);m_device->SetTransform(D3DTS_PROJECTION,&m_projection);m_device->SetFVF(RL360_FVF);}}
void Graphics::EndFrame(){if(!m_device)return;if(m_sceneOpen){m_device->EndScene();m_sceneOpen=false;}m_device->Present(0,0,0,0);}
void Graphics::DrawFloor(float w,float d,D3DCOLOR c){if(!m_device||!m_sceneOpen)return;LitVertex v[6]={{-w,0,-d,c},{-w,0,d,c},{w,0,d,c},{-w,0,-d,c},{w,0,d,c},{w,0,-d,c}};D3DXMATRIX world;D3DXMatrixIdentity(&world);m_device->SetTransform(D3DTS_WORLD,&world);m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,2,v,sizeof(LitVertex));}
void Graphics::DrawCube(float x,float y,float z,float w,float h,float d,D3DCOLOR c){DrawCubeYaw(x,y,z,w,h,d,0,c);}
void Graphics::DrawCubeYaw(float x,float y,float z,float w,float h,float d,float yaw,D3DCOLOR color)
{
 if(!m_device||!m_sceneOpen)return;LitVertex v[36];for(int i=0;i<36;++i){v[i]=g_cubeVertices[i];v[i].color=color;}
 D3DXMATRIX s,r,t,world;D3DXMatrixScaling(&s,w,h,d);D3DXMatrixRotationY(&r,yaw);D3DXMatrixTranslation(&t,x,y,z);world=s*r*t;m_device->SetTransform(D3DTS_WORLD,&world);m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,12,v,sizeof(LitVertex));
}
void Graphics::DrawCubeBasis(float x,float y,float z,float w,float h,float d,const D3DXVECTOR3&r,const D3DXVECTOR3&u,const D3DXVECTOR3&f,D3DCOLOR color){if(!m_device||!m_sceneOpen)return;LitVertex v[36];for(int i=0;i<36;++i){v[i]=g_cubeVertices[i];v[i].color=color;}D3DXMATRIX world;D3DXMatrixIdentity(&world);world._11=r.x*w;world._12=r.y*w;world._13=r.z*w;world._21=u.x*h;world._22=u.y*h;world._23=u.z*h;world._31=f.x*d;world._32=f.y*d;world._33=f.z*d;world._41=x;world._42=y;world._43=z;m_device->SetTransform(D3DTS_WORLD,&world);m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,12,v,sizeof(LitVertex));}
void Graphics::DrawSphere(float x,float y,float z,float radius,D3DCOLOR color)
{
 if(!m_device||!m_sceneOpen)return;const int rings=8,slices=12;LitVertex v[rings*slices*6];int n=0;const float pi=3.14159265358979323846f;
 for(int r=0;r<rings;++r){float p0=-pi*0.5f+pi*(float)r/rings,p1=-pi*0.5f+pi*(float)(r+1)/rings;
  for(int s=0;s<slices;++s){float t0=2*pi*(float)s/slices,t1=2*pi*(float)(s+1)/slices;
   float ax[4]={(float)cos(p0)*(float)cos(t0),(float)cos(p0)*(float)cos(t1),(float)cos(p1)*(float)cos(t0),(float)cos(p1)*(float)cos(t1)};
   float ay[4]={(float)sin(p0),(float)sin(p0),(float)sin(p1),(float)sin(p1)};
   float az[4]={(float)cos(p0)*(float)sin(t0),(float)cos(p0)*(float)sin(t1),(float)cos(p1)*(float)sin(t0),(float)cos(p1)*(float)sin(t1)};
   LitVertex tri[6]={{ax[0],ay[0],az[0],color},{ax[2],ay[2],az[2],color},{ax[3],ay[3],az[3],color},{ax[0],ay[0],az[0],color},{ax[3],ay[3],az[3],color},{ax[1],ay[1],az[1],color}};
   for(int k=0;k<6;++k)v[n++]=tri[k];
  }
 }
 D3DXMATRIX s,t,world;D3DXMatrixScaling(&s,radius,radius,radius);D3DXMatrixTranslation(&t,x,y,z);world=s*t;m_device->SetTransform(D3DTS_WORLD,&world);m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,n/3,v,sizeof(LitVertex));
}

static unsigned char FontRow(char ch,int row)
{
    static const unsigned char font[36][7]={
      {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
      {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
      {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
      {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
      {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
      {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
      {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
      {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
      {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
      {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
      {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
      {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
      {14,17,17,15,1,1,14}
    };
    if(ch>='a'&&ch<='z')ch=(char)(ch-'a'+'A');
    if(ch>='A'&&ch<='Z')return font[ch-'A'][row];
    if(ch>='0'&&ch<='9')return font[26+ch-'0'][row];
    if(ch=='-')return row==3?14:0;
    if(ch==':')return (row==2||row==5)?4:0;
    if(ch=='.')return row==6?4:0;
    if(ch=='>')return (row==2?16:(row==3?8:(row==4?16:0)));
    if(ch=='/')return (unsigned char)(row==0?1:(row==1?2:(row==2?2:(row==3?4:(row==4?8:(row==5?8:16))))));
    if(ch=='+')return (row==3?31:(row==2||row==4?4:0));
    return 0;
}
void Graphics::DrawRect(float x,float y,float w,float h,D3DCOLOR color)
{
 if(!m_device||!m_sceneOpen)return;
 D3DXMATRIX oldView=m_view,oldProjection=m_projection,identity,ortho;
 D3DXMatrixIdentity(&identity);D3DXMatrixOrthoOffCenterLH(&ortho,0,1280,720,0,-1,1);
 m_device->SetTransform(D3DTS_WORLD,&identity);m_device->SetTransform(D3DTS_VIEW,&identity);m_device->SetTransform(D3DTS_PROJECTION,&ortho);m_device->SetRenderState(D3DRS_ZENABLE,FALSE);m_device->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);m_device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);m_device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
 LitVertex v[6]={{x,y,0,color},{x+w,y,0,color},{x+w,y+h,0,color},{x,y,0,color},{x+w,y+h,0,color},{x,y+h,0,color}};
 m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,2,v,sizeof(LitVertex));
 m_device->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);m_device->SetRenderState(D3DRS_ZENABLE,TRUE);m_device->SetTransform(D3DTS_VIEW,&oldView);m_device->SetTransform(D3DTS_PROJECTION,&oldProjection);
}
void Graphics::DrawText(const char* text,int x,int y,int scale,D3DCOLOR color)
{
 if(!m_device||!m_sceneOpen||!text||scale<1)return;
 D3DXMATRIX oldView=m_view,oldProjection=m_projection,identity,ortho;
 D3DXMatrixIdentity(&identity);D3DXMatrixOrthoOffCenterLH(&ortho,0,1280,720,0,-1,1);
 m_device->SetTransform(D3DTS_WORLD,&identity);m_device->SetTransform(D3DTS_VIEW,&identity);m_device->SetTransform(D3DTS_PROJECTION,&ortho);
 for(const char*p=text;*p;++p){
  if(*p!=' '){
   LitVertex v[210];int count=0;
   for(int row=0;row<7;++row){unsigned char bits=FontRow(*p,row);
    for(int col=0;col<5;++col)if(bits&(1<<(4-col))){
     float x0=(float)x+col*scale,y0=(float)y+row*scale,x1=x0+scale-1,y1=y0+scale-1;
     v[count].x=x0;v[count].y=y0;v[count].z=0;v[count++].color=color;
     v[count].x=x1;v[count].y=y0;v[count].z=0;v[count++].color=color;
     v[count].x=x1;v[count].y=y1;v[count].z=0;v[count++].color=color;
     v[count].x=x0;v[count].y=y0;v[count].z=0;v[count++].color=color;
     v[count].x=x1;v[count].y=y1;v[count].z=0;v[count++].color=color;
     v[count].x=x0;v[count].y=y1;v[count].z=0;v[count++].color=color;
    }
   }
   if(count)m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,count/3,v,sizeof(LitVertex));
  }
  x+=6*scale;
 }
 m_device->SetTransform(D3DTS_VIEW,&oldView);m_device->SetTransform(D3DTS_PROJECTION,&oldProjection);
}
