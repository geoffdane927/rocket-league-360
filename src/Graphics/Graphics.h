#ifndef RL360_GRAPHICS_H
#define RL360_GRAPHICS_H
#include <xtl.h>
#include <d3d9.h>
#include <d3dx9.h>
class Graphics
{
public:
    Graphics(); ~Graphics();
    bool Initialize(); void Shutdown();
    void BeginFrame(D3DCOLOR clearColor); void EndFrame();
    void SetCamera(const D3DXVECTOR3& eye,const D3DXVECTOR3& target,const D3DXVECTOR3& up,
                   float fieldOfView,float nearClip,float farClip);
    void DrawFloor(float halfWidth,float halfDepth,D3DCOLOR color);
    void DrawCube(float x,float y,float z,float width,float height,float depth,D3DCOLOR color);
    void DrawCubeYaw(float x,float y,float z,float width,float height,float depth,float yaw,D3DCOLOR color);
    void DrawCubeBasis(float x,float y,float z,float width,float height,float depth,const D3DXVECTOR3& right,const D3DXVECTOR3& up,const D3DXVECTOR3& forward,D3DCOLOR color);
    void DrawSphere(float x,float y,float z,float radius,D3DCOLOR color);
    void DrawRect(float x,float y,float width,float height,D3DCOLOR color);
    void DrawText(const char* text,int x,int y,int scale,D3DCOLOR color);
    bool IsReady() const;
private:
    LPDIRECT3D9 m_d3d; LPDIRECT3DDEVICE9 m_device;\n    LPDIRECT3DVERTEXSHADER9 m_vertexShader; LPDIRECT3DPIXELSHADER9 m_pixelShader;\n    LPDIRECT3DVERTEXDECLARATION9 m_vertexDeclaration;
    D3DXMATRIX m_view,m_projection; bool m_sceneOpen;
    Graphics(const Graphics&); Graphics& operator=(const Graphics&);
};
#endif
