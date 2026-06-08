# Touche

Touche is a small 3D lawn mowing game prototype written in C++ with raylib.

## Current Prototype

- 3D garden grid.
- Placeholder player capsule.
- Tractor/mower model loaded from `assets/models/Tractor.glb`.
- Keyboard, mouse, and controller input.
- Stamina drain and resting.
- Grass cells change from long grass to cut grass.
- Simple completion loop when 95% of the garden is mowed.
- Start screen and end-of-day summary.
- Run timer and rest counter.
- Coded placeholder props: trees, flower beds, rocks, fence, and shed.
- Non-mowable path and prop areas.
- Simple collision against trees, rocks, and flower beds.
- Toggleable debug overlay.
- Basic mower, footsteps, and ambience audio hooks.

## Controls

Keyboard and mouse:

- `WASD`: move
- Mouse: camera look
- `Left Mouse` or `E`: mow
- `Left Shift`: sprint
- `R`: rest
- `Enter` or `Space`: reset after finishing the garden
- `F1`: toggle debug overlay
- `Esc`: pause

Controller:

- Left stick: move
- Right stick: camera look
- Right trigger or `A`: mow
- Left bumper: sprint
- `Y`: rest
- `A`: reset after finishing the garden
- Back/View: toggle debug overlay
- Start/Menu: pause

## Windows Setup

This workspace does not currently have `cmake`, `g++`, or `cl` available in the shell, so install a C++ build setup before compiling.

Recommended beginner path:

1. Install Visual Studio 2022 Community.
2. During install, select `Desktop development with C++`.
3. Install CMake if Visual Studio does not add it to your terminal path.
4. From a Developer PowerShell or Developer Command Prompt:

```powershell
cmake -S . -B build
cmake --build build --config Debug
.\build\Debug\touche.exe
```

The CMake file will try to use an installed raylib package first. If it cannot find raylib, it will download raylib 5.5 during configure.

## Asset Notes

See [docs/asset-list.md](docs/asset-list.md) for the asset manifest and cleanup notes.
