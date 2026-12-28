# Building & command-line options

## Requirements

- C++20 compiler (g++ or MSVC), OpenGL 3.3+ core profile
- SDL2 + libpng development files (standalone app)
- X11 + Xrandr development files (XScreenSaver hack binary, Linux only)
- Linux dev build: `make` + `pkg-config`; cross-platform/CI: CMake

Core OpenGL functions are linked directly via GLVND on Linux (`-lGL`), loaded
at runtime on Windows (`src/glload.cpp`, since opengl32.dll only exports
GL 1.1), and taken from `<OpenGL/gl3.h>` on macOS. No GLEW/GLAD/GLFW.

### Debian / Ubuntu

```sh
sudo apt install g++ make pkg-config cmake libsdl2-dev libpng-dev \
                 libx11-dev libxrandr-dev libgl1-mesa-dev
```

### Fedora

```sh
sudo dnf install gcc-c++ make pkgconf-pkg-config cmake SDL2-devel libpng-devel \
                 libX11-devel libXrandr-devel mesa-libGL-devel
```

### Arch / EndeavourOS

```sh
sudo pacman -S gcc make pkgconf cmake sdl2 libpng libx11 libxrandr libglvnd
```

### macOS

```sh
brew install sdl2 libpng cmake
```

### Windows

Install [vcpkg](https://vcpkg.io), then:

```sh
vcpkg install sdl2:x64-windows libpng:x64-windows zlib:x64-windows
cmake -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

## Build

```sh
make                             # both binaries (primary Linux dev build)
make clean

cmake -B build && cmake --build build   # cross-platform; ./build/screensaver
                                         # (+ maze-xscreensaver on Linux)
```

`make` builds two binaries from the same engine:

| Binary | Entry point | Links |
|--------|-------------|-------|
| `screensaver` | `src/main.cpp` (SDL2 window + events) | SDL2, GL, libpng |
| `maze-xscreensaver` | `src/xmain.cpp` (X11/GLX) | X11, GL, libpng — no SDL |

Run from the project root (or keep `assets/` next to the executable — the hack
resolves assets exe-relative, the SDL app cwd-relative).

## Interactive mode

Running `./screensaver` with no arguments **is** the interactive mode: a
resizable window opens and the camera starts flying immediately. Close the
window or press ESC to quit (plays the CRT power-off first).

## Command-line options

Both binaries support headless rendering for testing:

```sh
./screensaver --shot /tmp/x.bmp --frames 300          # render N frames, save BMP, exit
./screensaver --shot /tmp/s.bmp --frames 480 --seq 40 # every 40th frame: s-0000.bmp, ...
```

| Flag | Meaning |
|------|---------|
| `--shot FILE` | headless: render, save BMP, exit |
| `--frames N` | number of frames to render in shot mode |
| `--seq N` | with `--shot`: save every Nth frame as `FILE-NNNN.bmp` |
| `--theme N` | color theme 0-4 (Classic 95, Vaporwave, Matrix, Sunset, Mono) |
| `--algo N` | maze algorithm 0-3 (backtracker, Prim, Kruskal, binary tree) |
| `--size N` | maze size 12 / 16 / 20 |
| `--pics 0..1` | poster chance per wall segment (default ~0.07) |
| `--vapor` / `--no-crt` / `--no-minimap` / `--no-chaos` | feature toggles |
| `--show-help` | start with the help overlay visible |
| `--paused` | start paused |
| `--fullscreen` | start fullscreen |
| `--off-at N` | trigger the power-off sequence at frame N (regression hook) |

`maze-xscreensaver` additionally accepts the standard XScreenSaver arguments
(`-window-id`, `-root`, `-display`, `-fps`) plus `--all-monitors` (one
borderless window per RandR monitor). Shot mode uses a fixed 1/60 s timestep;
interactive dt is clamped to 0.1 s.

Note: runtime flags are persisted to `screensaver.cfg` on exit — write the
config file before a screenshot run if you need deterministic output.

## Verifying a build

```sh
make 2>&1 | tee /tmp/build.log | grep -i warning   # must stay warning-free
./screensaver --shot /tmp/x.bmp --frames 30           # smoke test
ffmpeg -y -loglevel error -i /tmp/x.bmp /tmp/x.png    # BMP -> PNG for viewing
```

Maze generators were validated with an ad-hoc flood-fill connectivity test
(200 seeds x 4 algorithms); re-run something equivalent after touching
`src/maze.cpp`.

## Code layout

```
src/main.cpp     SDL2 window + event pump (standalone binary)
src/xmain.cpp    X11/GLX entry point (XScreenSaver hack binary)
src/app.hpp/.cpp toolkit-agnostic App class driving everything else
src/maze.*       grid maze + 4 generation algorithms
src/camera.*     corridor flight, chaotic mode
src/renderer.*   world shaders, meshes, fog, themes, posters, vaporwave grade
src/texture.*    PNG loading (libpng) + runtime picture atlas
src/minimap.*    self-drawing overlay
src/text.*       green terminal help overlay (font atlas quads)
src/postfx.*     FBO + CRT fullscreen pass (boot/power-off/CRT)
src/math.hpp     minimal vec/mat helpers
src/gl.hpp       platform GL includes
src/glload.cpp   Windows-only runtime GL core-function loader
src/glutil.*     shader compile/link with error logs
```

**Architecture rule:** `App` never touches SDL or X11 — only the two entry
points do. `App::render()` renders into whatever framebuffer is bound, which
is what lets both frontends drive the same engine unchanged. New platform
frontends = new entry point only. See `AGENTS.md` for coding conventions.
