#include "Graphics/Graphics.h"

int main()
{
    Graphics graphics;

    if (!graphics.Initialize())
        return -1;

    // Temporary renderer test scene. These primitives will be replaced by
    // arena meshes, a ball mesh, and car models as those systems are added.
    for (;;)
    {
        graphics.BeginFrame(D3DCOLOR_XRGB(12, 24, 42));

        graphics.DrawFloor(30.0f, 55.0f, D3DCOLOR_XRGB(35, 105, 65));

        // Simple goal frames at either end of the test pitch.
        graphics.DrawCube(-5.0f, 1.5f, 42.0f, 10.0f, 3.0f, 0.5f,
                          D3DCOLOR_XRGB(30, 110, 235));
        graphics.DrawCube(-5.0f, 1.5f, -42.0f, 10.0f, 3.0f, 0.5f,
                          D3DCOLOR_XRGB(235, 105, 25));

        // Placeholder car and ball geometry.
        graphics.DrawCube(0.0f, 0.65f, -8.0f, 2.0f, 1.0f, 3.2f,
                          D3DCOLOR_XRGB(35, 115, 245));
        graphics.DrawCube(0.0f, 1.0f, 1.0f, 1.9f, 1.9f, 1.9f,
                          D3DCOLOR_XRGB(235, 235, 235));

        graphics.EndFrame();
    }

    graphics.Shutdown();
    return 0;
}
