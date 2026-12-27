# 3D Maze — Windows 95 screensaver recreation (OpenGL)

A modern OpenGL recreation of the classic Windows 95 "3D Maze" screensaver:
procedurally generated maze, first-person fly-through camera, flat-shaded
textured walls with distance fog. Plus the fun additions:

- **Textured surfaces** — tiling panel/grid/tile modulation textures on walls,
  floor and ceiling (theme colors still drive the hue)
- **Wall posters** — ~7% of walls get a fun picture hung on them (smiley,
  rubber duck, pizza, cat, skull, ghost, star, fish, and a Win95 "MAZE.DLL NOT
  FOUND" error dialog). Drop your own PNGs into `assets/pictures/` to replace
  or extend the set — no code changes needed
- **Self-drawing minimap** — top-right overlay that reveals itself as the
  camera explores: white bars are walls, bright green dashes are passages
  between explored cells, dim green dashes are openings into unexplored
  territory, pink marker + cone show position and heading
- **CRT shader mode** — scanlines, chromatic aberration, curvature, vignette,
  flicker
- **Green terminal help overlay** — press H to toggle an on-screen help panel
  in old-terminal phosphor-green monospace; it is rendered into the scene
  framebuffer, so the CRT shader affects it too
- **Maze variety pack** — recursive backtracker, Prim's, Kruskal's, binary tree
- **Chaotic camera** — clips through walls, barrel rolls, speed wobble
  (off by default; press X for the original's disorienting flight)
- **Vaporwave lighting** — animated gradient color grade over the flat shading
- **5 color themes** — Classic 95, Vaporwave, Matrix, Sunset, Mono

## Requirements

Already present on this machine, nothing to install:

- g++ (C++20), make, pkg-config
- SDL2 and libpng development files
- OpenGL 3.3+ core profile (verified: 4.6, NVIDIA)

Core OpenGL functions are linked directly through GLVND (`-lGL`), so no
GLEW/GLAD/GLFW and no cmake are needed.

## Build & run

```sh
make
./screensaver        # interactive mode: opens a window and starts flying
```

Run from the project root so the app finds the `assets/` directory.

## Interactive mode

Running `./screensaver` with no arguments IS the interactive mode: a resizable
window opens, the camera starts flying through the maze immediately, and the
keyboard controls below are live. Close the window or press ESC to quit.
(The `--shot` flag instead runs headless: render N frames, save BMPs, exit —
used for testing.)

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
| X     | toggle chaotic camera (off by default) |
| SPACE | pause/resume flight |
| F     | toggle fullscreen |
| H     | toggle on-screen help (green terminal overlay) |

## Textures & posters

```
assets/textures/{wall,floor,ceiling}.png   tiling grayscale modulation maps
assets/pictures/*.png                      wall posters (any size; square best)
assets/font/terminal.png                   help-overlay font atlas (see
                                           texture-requirements.md §2.3)
tools/generate_assets.py                   regenerates the starter set (pure
                                           stdlib Python, no PIL needed)
```

The app packs every PNG in `assets/pictures/` into a runtime texture atlas at
startup. To use your own images (AI-generated or otherwise), just drop PNGs
into that folder — they are picked up on the next launch. Posters are hung on
both faces of a wall, aspect-preserved, at ~7% of wall segments by default.

## Scripted screenshots (headless testing)

```sh
./screensaver --shot /tmp/maze.bmp --frames 150
./screensaver --shot /tmp/vapor.bmp --theme 1 --vapor --frames 300
./screensaver --shot /tmp/seq.bmp --frames 480 --seq 40   # every 40th frame
./screensaver --shot /tmp/pics.bmp --pics 1               # poster on every wall
./screensaver --shot /tmp/help.bmp --show-help            # help overlay visible
```

Options: `--theme N`, `--algo N`, `--pics 0..1` (poster chance), `--vapor`,
`--no-crt`, `--no-minimap`, `--no-chaos`, `--seq N`, `--show-help`.

## Code layout

```
src/main.cpp     SDL2 window + event pump (the only SDL-dependent file)
src/app.hpp/.cpp toolkit-agnostic App class driving everything else
src/maze.*       grid maze + 4 generation algorithms
src/camera.*     corridor flight, chaotic mode
src/renderer.*   world shaders, meshes, fog, themes, posters, vaporwave grade
src/texture.*    PNG loading (libpng) + runtime picture atlas
src/minimap.*    self-drawing overlay
src/text.*       green terminal help overlay (font atlas quads)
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
