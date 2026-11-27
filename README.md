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

## Visual Studio 2010 build

Open `RocketLeague360.sln` in Visual Studio 2010 and select either **Debug | Xbox 360** or **Release | Xbox 360**. The accompanying `RocketLeague360.vcxproj` lists all source files and headers and is configured to produce `RocketLeague360.xex` in the selected configuration folder.

**Important:** this is an Xbox 360 XDK project, not a Win32 desktop project. Visual Studio 2010 must have the Xbox 360 XDK's **Xbox 360 platform integration, compiler, headers and libraries** installed. Installing Visual Studio 2010 by itself is not sufficient. If Visual Studio reports that the Xbox 360 platform/toolset is unavailable, the project files are present but the local XDK build integration is missing; the solution cannot supply that compiler.

This source and project have not yet been compiled against your exact XDK or run on your console. Verify the XDK installation and build before treating the output as tested.

## Controls

- RT: throttle; LT: brake/reverse.
- Left stick: ground steering; in air, pitch and yaw.
- B: boost; A: jump, second jump or dodge.
- LB: air roll and powerslide; X: powerslide.
- Y: toggle ball cam; right stick: look around; Start: pause.
- Menus: D-pad or left stick up/down, A select, B back.

## Physics accuracy

The controls and several simulation details have been brought closer to Rocket League/RocketSim, including the Octane simulation hitbox offset, air-control torque scaling, held-jump timing, and car/ball collision friction and restitution. It is still not one-to-one: the four-wheel Bullet suspension/friction solver and the original curved arena collision mesh are not ported. See `docs/PHYSICS.txt`.
