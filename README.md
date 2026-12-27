# 3D Maze — Windows 95 screensaver recreation (OpenGL)

A modern OpenGL recreation of the classic Windows 95 "3D Maze" screensaver:
procedurally generated maze, first-person fly-through camera, flat-shaded
walls with distance fog. Plus the fun additions:

- **Self-drawing minimap** — top-right overlay that reveals itself as the camera explores
- **CRT shader mode** — scanlines, chromatic aberration, curvature, vignette, flicker
- **Maze variety pack** — recursive backtracker, Prim's, Kruskal's, binary tree
- **Chaotic camera** — clips through walls, barrel rolls, speed wobble (on by default, like the original's famously disorienting flight)
- **Vaporwave lighting** — animated gradient color grade over the flat shading
- **5 color themes** — Classic 95, Vaporwave, Matrix, Sunset, Mono

## Requirements

Already present on this machine, nothing to install:

- g++ (C++20), make, pkg-config
- SDL2 development files
- OpenGL 3.3+ core profile (verified: 4.6, NVIDIA)

Core OpenGL functions are linked directly through GLVND (`-lGL`), so no
GLEW/GLAD/GLFW and no cmake are needed.

## Build & run

```sh
make
./screensaver
```

## Controls

| Key   | Action |
|-------|--------|
| ESC   | quit |
| N     | new maze (same algorithm, new seed) |
| A     | cycle maze algorithm and regenerate |
| T     | cycle color theme |
| V     | toggle vaporwave lighting |
| C     | toggle CRT shader |
| M     | toggle minimap |
| X     | toggle chaotic camera |
| SPACE | pause/resume flight |
| F     | toggle fullscreen |
| H     | print controls |

## Scripted screenshots (headless testing)

```sh
./screensaver --shot /tmp/maze.bmp --frames 150
./screensaver --shot /tmp/vapor.bmp --theme 1 --vapor --frames 300
./screensaver --shot /tmp/seq.bmp --frames 480 --seq 40   # every 40th frame: seq-0000.bmp, seq-0040.bmp, ...
```

Renders N frames, saves 24-bit BMPs, exits. Options: `--theme N`, `--algo N`,
`--vapor`, `--no-crt`, `--no-minimap`, `--no-chaos`, `--seq N`.

## Code layout

```
src/main.cpp     SDL2 window + event pump (the only SDL-dependent file)
src/app.hpp/.cpp toolkit-agnostic App class driving everything else
src/maze.*       grid maze + 4 generation algorithms
src/camera.*     corridor flight, chaotic mode
src/renderer.*   world shaders, meshes, fog, themes, vaporwave grade
src/minimap.*    self-drawing overlay
src/postfx.*     FBO + CRT fullscreen pass
src/math.hpp     minimal vec/mat helpers
src/gl.hpp       core GL prototypes via GLVND (no loader library)
```

## Phase 2: real XScreenSaver module

`App` never touches SDL — only `main.cpp` does. To wrap this as an actual
XScreenSaver hack later:

```sh
sudo pacman -S xscreensaver
```

Then write a new entry point that uses the XScreenSaver hack API
(`xscreensaver.h`: create the window, get the X display/window, map X11
events to `App::Key`) and calls `app.update(dt)` / `app.render()` from the
hack's draw callback. `App::render()` renders into whatever framebuffer is
bound, so it works unchanged inside the screensaver window.
