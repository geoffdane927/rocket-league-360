#include "Graphics.h"

struct LitVertex
{
    float x, y, z;
    D3DCOLOR color;
};

#define RL360_FVF (D3DFVF_XYZ | D3DFVF_DIFFUSE)

static const LitVertex g_cubeVertices[36] =
{
    // Front
    {-0.5f,-0.5f,-0.5f,0}, {-0.5f, 0.5f,-0.5f,0}, { 0.5f, 0.5f,-0.5f,0},
    {-0.5f,-0.5f,-0.5f,0}, { 0.5f, 0.5f,-0.5f,0}, { 0.5f,-0.5f,-0.5f,0},
    // Back
    { 0.5f,-0.5f, 0.5f,0}, { 0.5f, 0.5f, 0.5f,0}, {-0.5f, 0.5f, 0.5f,0},
    { 0.5f,-0.5f, 0.5f,0}, {-0.5f, 0.5f, 0.5f,0}, {-0.5f,-0.5f, 0.5f,0},
    // Left
    {-0.5f,-0.5f, 0.5f,0}, {-0.5f, 0.5f, 0.5f,0}, {-0.5f, 0.5f,-0.5f,0},
    {-0.5f,-0.5f, 0.5f,0}, {-0.5f, 0.5f,-0.5f,0}, {-0.5f,-0.5f,-0.5f,0},
    // Right
    { 0.5f,-0.5f,-0.5f,0}, { 0.5f, 0.5f,-0.5f,0}, { 0.5f, 0.5f, 0.5f,0},
    { 0.5f,-0.5f,-0.5f,0}, { 0.5f, 0.5f, 0.5f,0}, { 0.5f,-0.5f, 0.5f,0},
    // Top
    {-0.5f, 0.5f,-0.5f,0}, {-0.5f, 0.5f, 0.5f,0}, { 0.5f, 0.5f, 0.5f,0},
    {-0.5f, 0.5f,-0.5f,0}, { 0.5f, 0.5f, 0.5f,0}, { 0.5f, 0.5f,-0.5f,0},
    // Bottom
    {-0.5f,-0.5f, 0.5f,0}, {-0.5f,-0.5f,-0.5f,0}, { 0.5f,-0.5f,-0.5f,0},
    {-0.5f,-0.5f, 0.5f,0}, { 0.5f,-0.5f,-0.5f,0}, { 0.5f,-0.5f, 0.5f,0}
};

Graphics::Graphics()
    : m_d3d(0), m_device(0), m_sceneOpen(false)
{
    D3DXMatrixIdentity(&m_view);
    D3DXMatrixIdentity(&m_projection);
}

Graphics::~Graphics()
{
    Shutdown();
}

bool Graphics::Initialize()
{
    if (m_device)
        return true;

    m_d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!m_d3d)
        return false;

    D3DPRESENT_PARAMETERS pp;
    ZeroMemory(&pp, sizeof(pp));
    pp.BackBufferWidth = 1280;
    pp.BackBufferHeight = 720;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferCount = 2;
    pp.MultiSampleType = D3DMULTISAMPLE_NONE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.hDeviceWindow = 0;
    pp.Windowed = FALSE;
    pp.EnableAutoDepthStencil = TRUE;
    pp.AutoDepthStencilFormat = D3DFMT_D24S8;
    pp.FullScreen_RefreshRateInHz = 60;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    HRESULT hr = m_d3d->CreateDevice(
        D3DADAPTER_DEFAULT,
        D3DDEVTYPE_HAL,
        0,
        D3DCREATE_HARDWARE_VERTEXPROCESSING,
        &pp,
        &m_device);

    if (FAILED(hr) || !m_device)
    {
        Shutdown();
        return false;
    }

    m_device->SetRenderState(D3DRS_LIGHTING, FALSE);
    m_device->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    m_device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    m_device->SetRenderState(D3DRS_DITHERENABLE, TRUE);
    m_device->SetFVF(RL360_FVF);

    SetCamera(D3DXVECTOR3(0.0f, 7.0f, -17.0f),
              D3DXVECTOR3(0.0f, 1.0f, 0.0f),
              D3DX_PI / 3.0f, 0.1f, 5000.0f);
    return true;
}

void Graphics::Shutdown()
{
    if (m_sceneOpen && m_device)
    {
        m_device->EndScene();
        m_sceneOpen = false;
    }

    if (m_device)
    {
        m_device->Release();
        m_device = 0;
    }

    if (m_d3d)
    {
        m_d3d->Release();
        m_d3d = 0;
    }
}

bool Graphics::IsReady() const
{
    return m_device != 0;
}

void Graphics::SetCamera(const D3DXVECTOR3& eye,
                         const D3DXVECTOR3& target,
                         float fieldOfView,
                         float nearClip,
                         float farClip)
{
    D3DXVECTOR3 up(0.0f, 1.0f, 0.0f);
    D3DXMatrixLookAtLH(&m_view, &eye, &target, &up);
    D3DXMatrixPerspectiveFovLH(&m_projection, fieldOfView,
                               16.0f / 9.0f, nearClip, farClip);

    if (m_device)
    {
        m_device->SetTransform(D3DTS_VIEW, &m_view);
        m_device->SetTransform(D3DTS_PROJECTION, &m_projection);
    }
}

void Graphics::BeginFrame(D3DCOLOR clearColor)
{
    if (!m_device)
        return;

    m_device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                    clearColor, 1.0f, 0);

    if (SUCCEEDED(m_device->BeginScene()))
    {
        m_sceneOpen = true;
        m_device->SetTransform(D3DTS_VIEW, &m_view);
        m_device->SetTransform(D3DTS_PROJECTION, &m_projection);
        m_device->SetFVF(RL360_FVF);
    }
}

void Graphics::EndFrame()
{
    if (!m_device)
        return;

    if (m_sceneOpen)
    {
        m_device->EndScene();
        m_sceneOpen = false;
    }

    m_device->Present(0, 0, 0, 0);
}

void Graphics::DrawFloor(float halfWidth, float halfDepth, D3DCOLOR color)
{
    if (!m_device || !m_sceneOpen)
        return;

    LitVertex v[6] =
    {
        {-halfWidth, 0.0f, -halfDepth, color},
        {-halfWidth, 0.0f,  halfDepth, color},
        { halfWidth, 0.0f,  halfDepth, color},
        {-halfWidth, 0.0f, -halfDepth, color},
        { halfWidth, 0.0f,  halfDepth, color},
        { halfWidth, 0.0f, -halfDepth, color}
    };

    D3DXMATRIX world;
    D3DXMatrixIdentity(&world);
    m_device->SetTransform(D3DTS_WORLD, &world);
    m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 2, v, sizeof(LitVertex));
}

void Graphics::DrawCube(float x, float y, float z,
                        float width, float height, float depth,
                        D3DCOLOR color)
{
    if (!m_device || !m_sceneOpen)
        return;

    LitVertex vertices[36];
    unsigned int i;
    for (i = 0; i < 36; ++i)
    {
        vertices[i] = g_cubeVertices[i];
        vertices[i].color = color;
    }

    D3DXMATRIX scale;
    D3DXMATRIX translation;
    D3DXMATRIX world;
    D3DXMatrixScaling(&scale, width, height, depth);
    D3DXMatrixTranslation(&translation, x, y, z);
    world = scale * translation;

    m_device->SetTransform(D3DTS_WORLD, &world);
    m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 12,
                              vertices, sizeof(LitVertex));
}
