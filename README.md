# Rocket League 360

An Xbox 360 Rocket League demake prototype using a compact Direct3D renderer and fixed-step vehicle/ball simulation.

## Current milestone

- Direct3D 9 graphics wrapper with cube, yaw-rotated cube and low-poly sphere drawing.
- 120 Hz fixed-step position-Verlet translation, separate from 60 Hz presentation.
- Xbox 360 controller input: RT accelerate, LT reverse, left stick steer, B boost, A jump, X handbrake.
- Octane hitbox-sized car prism and a ball with gravity, drag, bounce and car-contact impulse.
- Arena map with painted field markings, side/end walls and recessed blue/orange goals.
- Chase camera follows behind and above the car.

## Source layout

- `src/Graphics/` — Direct3D setup, camera and primitive drawing.
- `src/Physics/` — position-Verlet integration and collision response.
- `src/World/` — arena geometry.
- `src/main.cpp` — controller, fixed-step loop, camera and scene.
- `docs/PHYSICS.txt` — reference values, prototype tuning and limitations.

## Build notes

Target: Xbox 360 XDK-style C++ project. Include all source files under `src/` in the build. The project expects the Xbox 360 SDK headers and libraries, including `xtl.h`, `xinput.h` (normally supplied through the XDK headers), `d3d9.h`, and `d3dx9.h`. Add the appropriate Direct3D/D3DX libraries for the installed XDK.

This source has not yet been compiled against your exact XDK or run on your console. Verify XInput declarations and the Direct3D backend in the target SDK before treating it as a tested build.

## Physics accuracy

The current simulation is a useful first playable approximation, not bit-exact Rocket League physics. The car uses a ground-plane vehicle model rather than a complete four-wheel rigid-body solver. Curved arena collision, wall-riding, angular dynamics, flips, and exact hitbox-offset handling remain future work. See `docs/PHYSICS.txt`.
