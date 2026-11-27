#include "Graphics/Graphics.h"

// First camera milestone: the car is a plain Octane hitbox-sized prism.
// Forward is +Z, width is X, and height is Y.
static const float OCTANE_LENGTH = 118.01f;
static const float OCTANE_WIDTH  = 84.20f;
static const float OCTANE_HEIGHT = 36.16f;

int main()
{
    Graphics graphics;
    if (!graphics.Initialize())
        return -1;

    // The car origin is the centre of its hitbox in this prototype.
    const float carX = 0.0f;
    const float carZ = 0.0f;
    const float carY = OCTANE_HEIGHT * 0.5f;

    for (;;)
    {
        // Third-person chase camera: behind (-Z), above the car, looking
        // forward and slightly down. Recomputed every frame to follow motion.
        const D3DXVECTOR3 cameraEye(carX, carY + 92.0f, carZ - 285.0f);
        const D3DXVECTOR3 cameraTarget(carX, carY + 2.0f, carZ + 35.0f);
        graphics.SetCamera(cameraEye, cameraTarget,
                           D3DX_PI * 0.48f, 1.0f, 12000.0f);

        graphics.BeginFrame(D3DCOLOR_XRGB(105, 165, 210));
        graphics.DrawFloor(2048.0f, 4096.0f,
                           D3DCOLOR_XRGB(35, 112, 68));

        // Field-end markers make the camera's forward direction visible.
        graphics.DrawCube(-500.0f, 12.0f, 1800.0f,
                          1000.0f, 24.0f, 12.0f,
                          D3DCOLOR_XRGB(35, 105, 235));
        graphics.DrawCube(-500.0f, 12.0f, -1800.0f,
                          1000.0f, 24.0f, 12.0f,
                          D3DCOLOR_XRGB(235, 105, 35));

        // Exact Octane hitbox dimensions, rendered as a rectangular prism.
        graphics.DrawCube(carX, carY, carZ,
                          OCTANE_WIDTH, OCTANE_HEIGHT, OCTANE_LENGTH,
                          D3DCOLOR_XRGB(35, 115, 245));
        graphics.EndFrame();
    }

    graphics.Shutdown();
    return 0;
}
