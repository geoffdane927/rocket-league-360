# Rocket League 360

An Xbox 360 Rocket League demake prototype using a compact Direct3D renderer and fixed-step vehicle/ball simulation.

## Current milestone

- Direct3D 9 graphics wrapper with cube, yaw-rotated cube and low-poly sphere drawing.
- 120 Hz fixed-step position-Verlet translation, separate from 60 Hz presentation.
- Xbox 360 controller input mapped to Rocket League-style defaults: RT throttle, LT brake/reverse, left stick steering and aerial pitch/yaw, B boost, A jump/dodge, LB air roll/powerslide, X powerslide, Y ball cam, right-stick camera look.
- Octane hitbox-sized car prism and a ball with gravity, drag, bounce and car-contact impulse.
- Arena map with painted field markings, side/end walls and recessed blue/orange goals.
- Practice loop: score by sending the ball fully into either goal; the play pauses for 1.5 seconds, then resets the car and ball for another attempt.
- Ground throttle, steering and powerslide curves follow RocketSim reference curves; jump/flip timing and speed-scaled dodge are closer to Rocket League. Off-centre car/ball hits transfer angular momentum and tangential impulse.
- Chase camera follows behind and above the car; Y toggles ball cam.
- Main menu with Practice, Controls and Quit; in-game pause menu supports Resume, Restart Practice and Main Menu.
- Practice HUD tracks goals and boost; the car and ball reset after each scored goal.
- Standard Soccar small and large boost-pad positions, pickup amounts, and 4/10-second respawn timers; pads visibly darken while recharging.
- Lightweight 5x7 bitmap-font UI drawn with Direct3D primitives (no font asset dependency).
- Octane simulation hitbox now uses RocketSim's 120.507 x 86.6994 x 38.6591 uu box and 13.8757 / 20.755 uu forward/up offset.

## Source layout

- `src/Graphics/` — Direct3D setup, camera and primitive drawing.
- `src/Physics/` — position-Verlet integration and collision response.
- `src/World/` — arena geometry.
- `src/main.cpp` — controller, fixed-step loop, camera and scene.
- `docs/PHYSICS.txt` — reference values, prototype tuning and limitations.

## Build notes

Target: Xbox 360 XDK-style C++ project. Include all source files under `src/` in the build. The project expects the Xbox 360 SDK headers and libraries, including `xtl.h`, `xinput.h` (normally supplied through the XDK headers), `d3d9.h`, and `d3dx9.h`. Add the appropriate Direct3D/D3DX libraries for the installed XDK.

This source has not yet been compiled against your exact XDK or run on your console. Verify XInput declarations and the Direct3D backend in the target SDK before treating it as a tested build.

## Controls

- RT: throttle; LT: brake/reverse.
- Left stick: ground steering; in air, pitch and yaw.
- B: boost; A: jump, second jump or dodge.
- LB: air roll and powerslide; X: powerslide.
- Y: toggle ball cam; right stick: look around; Start: pause.
- Menus: D-pad or left stick up/down, A select, B back.

## Physics accuracy

The controls and several simulation details have been brought closer to Rocket League/RocketSim, including the Octane simulation hitbox offset, air-control torque scaling, held-jump timing, and car/ball collision friction and restitution. It is still not one-to-one: the four-wheel Bullet suspension/friction solver and the original curved arena collision mesh are not ported. See `docs/PHYSICS.txt`.
