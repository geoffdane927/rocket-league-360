# Rocket League 360

An Xbox 360 demake project focused on compact, console-friendly rendering and Rocket League-inspired vehicle/ball physics.

## Current milestone

The first code drop contains:
- A native Direct3D 9 graphics wrapper (`src/Graphics/`).
- A 720p/60 Hz device setup with depth buffering and vsync.
- A basic 3D primitive renderer (colored floor and cubes).
- An Octane-sized rectangular-prism car (118.01 x 84.20 x 36.16 uu) with a chase camera.
- A third-person chase-camera test scene in `src/main.cpp`, positioned behind and above the car.
- A physics reference document in `docs/PHYSICS.txt`.

The renderer is deliberately small. It currently uses CPU-side primitive vertices and `DrawPrimitiveUP` to keep the first milestone easy to inspect. Once the scene and camera are established, this should move to reusable vertex/index buffers and batched arena/car meshes.

## Project layout

- `src/Graphics/Graphics.h` — graphics engine interface.
- `src/Graphics/Graphics.cpp` — Direct3D device, camera, frame and primitive drawing.
- `src/main.cpp` — chase-camera renderer test scene with an Octane hitbox-sized box.
- `docs/PHYSICS.txt` — physics reference values, units, caveats and sources.

## Build notes

Target: Xbox 360 XDK-style C++ project. The source expects the Xbox 360 SDK headers and libraries, including `xtl.h`, `d3d9.h`, and `d3dx9.h`. Add `d3d9.lib` and `d3dx9.lib` to the link inputs if required by the installed XDK project configuration.

This initial commit has not been compiled on an Xbox 360 or against a specific XDK installation yet. XDK versions differ, so treat the device setup as the initial backend to validate in the target toolchain before building gameplay on top of it.

## Physics accuracy

The values in `docs/PHYSICS.txt` are reference targets, not a complete or bit-exact simulation. Rocket League's behavior also depends on collision solving, per-speed curves, contact response, damping, input timing and other code that is not represented by a list of constants.
