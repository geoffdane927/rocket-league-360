# Rocket League 360

An Xbox 360 demake project focused on compact, console-friendly rendering and Rocket League-inspired vehicle/ball physics.

## Project status

The repository is being initialized. The first milestone is a minimal graphics foundation and a documented physics reference. The physics values are reference targets, not a claim of bit-exact simulation; gameplay code will be calibrated and tested separately.

## Planned structure

- `src/Graphics/` — graphics device lifecycle, frame management, and primitive rendering.
- `src/main.cpp` — application entry point and render loop.
- `docs/PHYSICS.txt` — physics reference values, units, and implementation notes.

## Platform

Target: Xbox 360 homebrew/XDK-style C++ project. Exact compiler and SDK integration will be finalized against the installed XDK headers and build environment.
