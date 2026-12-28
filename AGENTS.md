# AGENTS.md — 3D Maze Screensaver

Windows 95 "3D Maze" screensaver recreation. C++20 + modern OpenGL, two
frontends (SDL2 standalone app, X11/GLX XScreenSaver hack) driving one
toolkit-agnostic engine. Run everything from the project root.

**Standing instruction (from the user): keep this file current.** When you
add features, change commands, or shift conventions, update AGENTS.md in the
same change — do not wait to be asked.

## Tech stack

- C++20, g++, `-Wall -Wextra` — builds must stay warning-free
- OpenGL 3.3 core profile (GLSL `#version 330 core`). Linux/macOS link core
  entry points directly (GLVND `-lGL` / OpenGL.framework, `GL_GLEXT_PROTOTYPES`
  in `src/gl.hpp`); Windows loads them at runtime via `src/glload.cpp`
  (opengl32.dll exports only GL 1.1). **No GLEW/GLAD/GLFW.**
- Build: plain Make + pkg-config (primary Linux dev build) **and** CMake
  (`CMakeLists.txt`, required for Windows/macOS/CI). No GLEW-style deps.
- SDL2 (standalone entry only), X11/GLX + Xrandr (hack entry only), libpng
  (simplified `png_image` API) for PNG decoding
- Python 3 stdlib only (zlib/struct) for asset generation — no PIL
- Dev machine: Arch/EndeavourOS, GNOME/Wayland (X11 apps run via XWayland),
  NVIDIA OpenGL 4.6

## Commands

```sh
make                         # builds BOTH binaries: screensaver + maze-xscreensaver
make clean
cmake -B build && cmake --build build   # alternative cross-platform build
                                        # (Windows/macOS/CI; hack target is UNIX-only)

./screensaver                # standalone SDL app (interactive)
./maze-xscreensaver          # standalone X11 window (interactive, same keys)
./maze-xscreensaver --all-monitors   # one borderless window per RandR monitor
./maze-xscreensaver --off-at N       # test hook: power-off at frame N, then exit
./maze-xscreensaver -fps     # FPS to stderr every 2 s

# Headless verification (both binaries support these):
./screensaver --shot /tmp/x.bmp --frames 300          # render N frames, save BMP, exit
./screensaver --shot /tmp/s.bmp --frames 480 --seq 40 # every 40th frame: s-0000.bmp, ...
# useful flags: --theme N --algo N --size N --pics 0..1 --vapor --no-crt
#               --no-minimap --no-chaos --show-help --paused --fullscreen --off-at N
ffmpeg -y -loglevel error -i /tmp/x.bmp /tmp/x.png    # BMP -> PNG for viewing
ffmpeg -pattern_type glob -i '/tmp/s-*.bmp' -filter_complex "scale=320:180,tile=5x4" \
       -frames:v 1 /tmp/montage.png                   # filmstrip montage

python3 tools/generate_assets.py   # REGENERATES + OVERWRITES assets/ starter set
./tools/install-xscreensaver.sh    # user-local XScreenSaver install (no root)
./tools/gnome-idle-screensaver.py  # GNOME/Wayland idle watcher (D-Bus, no xscreensaver)
                                   #   flags: --saver-delay S --lock-delay S --app CMD --dry-run
```

Verification workflow: build warning-free, run `--shot` (optionally `--seq`
+ ffmpeg montage) and actually look at the PNGs. Maze generators were
validated with an ad-hoc flood-fill connectivity test (200 seeds x 4 algos);
re-run something equivalent after touching `maze.cpp`.

Local CI test (podman, mirrors the linux job of `.github/workflows/build.yml`):

```sh
podman run --rm -v "$PWD:/src:ro,Z" ubuntu:24.04 bash -c 'set -e;
  cp -r /src /work; cd /work; export DEBIAN_FRONTEND=noninteractive;
  apt-get update -qq; apt-get install -y -qq --no-install-recommends
    g++ make pkg-config libsdl2-dev libpng-dev libx11-dev libxrandr-dev
    libgl1-mesa-dev libgl1-mesa-dri xvfb xauth;
  make clean; make -j$(nproc);
  xvfb-run -a ./screensaver --shot /tmp/smoke-sdl.bmp --frames 30;
  xvfb-run -a ./maze-xscreensaver --shot /tmp/smoke-x11.bmp --frames 30;
  echo CI-LINUX-JOB-OK'
```

**Always `make clean` after copying the tree into a container** — copied host
binaries/.o files get fresh timestamps, make considers them up to date, and
the host-glibc binary then fails in the container (`GLIBC_x.yy not found`).
Mount the repo read-only (`/src:ro,Z`) and build in the copy so artifacts
never pollute the working tree. Windows/macOS jobs cannot run in a Linux
container.

## Layout

```
Makefile                  both binaries; hack compiles sources directly (no SDL)
CMakeLists.txt            cross-platform build (SDL app everywhere, hack on UNIX)
LICENSE                   MIT
.github/workflows/build.yml  CI: Linux (make+smoke), Windows & macOS (CMake);
                             packages tarballs/zips, releases on v* tags
src/
  main.cpp                SDL2 entry: window, GL context, event pump
  xmain.cpp               X11/GLX entry: xscreensaver hack (-window-id/-root/-fps),
                          standalone window, and --all-monitors mode (one
                          override-redirect window + App + GL context per RandR
                          monitor; SIGTERM/ESC -> graceful power-off on all).
                          Quit loop must exit when any view is powering off and
                          all are done — NOT gated on the signal flag alone
                          (regression: black window hang). --off-at N regression
                          hook exercises this path.
  app.hpp/.cpp            App class: ALL state + logic, toolkit-agnostic
  maze.hpp/.cpp           grid maze, 4 generators (backtracker/Prim/Kruskal/binary tree)
  camera.hpp/.cpp         corridor waypoint flight + chaotic mode
  renderer.hpp/.cpp       world shaders, wall/floor/ceiling meshes, themes, posters
  texture.hpp/.cpp        PNG loading, runtime picture atlas, readPNGFile()
  minimap.hpp/.cpp        self-drawing overlay (walls/passages/frontier/camera)
  postfx.hpp/.cpp         FBO + fullscreen pass: CRT, boot, power-off
  text.hpp/.cpp           green-terminal text overlay (font atlas quads)
  math.hpp                Vec2/Vec3/Mat4, lookAt/perspective/ortho, lerpAngle
  gl.hpp                  GL includes + GL_GLEXT_PROTOTYPES (Linux/macOS);
                          Windows: core-function pointer declarations
  glload.cpp              Windows-only runtime GL core loader (called from
                          main.cpp after context creation; empty TU elsewhere)
  glutil.hpp/.cpp         shader compile/link helpers (compileShader/makeProgram;
                          names deliberately avoid GL entry-point names)
assets/
  textures/{wall,floor,ceiling}.png   tiling grayscale modulation maps
  pictures/*.png                      posters; packed into atlas at startup (alphabetical)
  font/terminal.png                   help font atlas (layout spec: texture-requirements.md §2.3)
tools/
  generate_assets.py      procedural starter assets (overwrites!)
  install-xscreensaver.sh user-local hack install
  maze-xscreensaver.xml   settings-GUI metadata (system-wide installs)
  gnome-idle-screensaver.py  Wayland idle watcher (stdlib + gdbus; polls
                             org.gnome.Mutter.IdleMonitor at .../IdleMonitor/Core,
                             falls back to parent path; best-effort lock check
                             via org.gnome.ScreenSaver.GetActive)
screensaver.cfg           runtime settings, rewritten on every exit
texture-requirements.md   spec for external LLMs generating assets
README.md                 SHORT user-facing docs: hero shot, quick start,
                          controls, screenshot gallery, feature bullets, links
                          into docs/ — no walls of text
docs/
  BUILDING.md             deps per distro, make/cmake, ALL CLI flags/test hooks
  DESKTOP-INTEGRATION.md  xscreensaver hack, Wayland watcher, portability matrix
  CONFIGURATION.md        screensaver.cfg keys, custom textures/posters
  screenshots/*.png       README imagery (hero, posters, vaporwave, help,
                          minimap, boot-sequence filmstrip)
```

## Conventions

- **Architecture rule:** no SDL/X11 includes outside `main.cpp`/`xmain.cpp`.
  `App` (app.hpp) is driven via `init/resize/update/render/onKey`; entry
  points own window, context, event loop, and frame pacing. New platform
  frontends = new entry point only.
- **Shaders** are raw string literals `R"(#version 330 core ...)"` embedded in
  the .cpp that uses them; `#version` must be the first line. Attribute
  locations are explicit (`layout(location=N)`); vertex layouts documented at
  the upload site.
- **Naming:** camelCase methods/members; private members trailing underscore
  (`wallMesh_`, `prog_`); constants `kPrefix` (`kThemes`, `kSizes`);
  `enum class` with PascalCase values. Files lowercase single words.
- **Style:** 4-space indent, opening brace on same line, pointer/reference
  attached to the type (`const char* p`, `std::string& err`).
- **Errors:** `bool` return + `std::string& err` out-param for init/load;
  logging via `printf`/`fprintf` with a `[module]` prefix (`[maze]`,
  `[config]`, `[textures]`).
- **Tolerant assets:** missing/corrupt files warn and fall back (white
  texture, no posters, disabled overlay) — never hard-crash on assets.
- **Config:** flat `key=value` file, tolerant parser, rewritten on exit;
  path configurable via `App::setConfigPath` (hack resolves exe-relative).
- **Testing hooks** live as CLI flags in the entry points (`--shot`, `--seq`,
  `--off-at`, `--pics`, ...), not separate test binaries. Shot mode uses a
  fixed 1/60 timestep; interactive dt is clamped to 0.1 s.
- **Comments** explain *why* (winding-order derivations, atlas row-flip
  logic), not *what*. No file headers, no license blocks.
- **Dependencies:** system libs only. Ask before adding any new one.
- **GL portability rule:** any NEW post-1.1 GL call must be added to BOTH
  `gl.hpp` (Windows pointer declaration) and `glload.cpp` (definition +
  loadOne entry), or Windows builds break. Linux/macOS need no change.
  macOS uses `<OpenGL/gl3.h>` (core profile) — plain gl.h lacks VAO functions.
- **Windows header hazards (learned from CI):** `gl.hpp` defines NOMINMAX
  before windows.h (min/max macros break std::min/std::max); never use
  `near`/`far` as identifiers (reserved macros — use zNear/zFar); helper
  functions must not share names with GL entry points (glutil's helpers are
  `compileShader`/`makeProgram`, not glCompileShader/glMakeProgram — a
  function/variable name clash is a hard error on Windows but a silent
  overload on Linux); new GL_* constants need #ifndef guards in gl.hpp.
- **SDL main rule (learned from CI):** `main.cpp` defines SDL_MAIN_HANDLED
  before including SDL.h and calls SDL_SetMainReady() first — without it
  SDL.h renames main→SDL_main on Windows only (not Linux), and the MSVC
  console-subsystem link fails with "unresolved external symbol main".
  Keep plain main(); do not add an SDL2main dependency casually.
- **Wayland multi-monitor:** clients cannot choose their output, so
  fullscreen-per-monitor goes through `xmain.cpp --all-monitors`
  (override-redirect windows positioned from RandR geometry), not the SDL
  app. The idle watcher defaults to it for this reason.

## Common changes (recipes)

- **New theme:** add a row to `kThemes[]` in `renderer.cpp` (index = config
  `theme` value); count updates automatically via `kThemeCount`.
- **New poster/texture:** drop a PNG in `assets/pictures/` (any name) or
  replace `assets/textures/*.png` (exact filenames); no code change. See
  `texture-requirements.md` for the hard constraints (seamless, light-gray
  modulation maps; opaque square posters).
- **New key binding:** add to `App::Key` (app.hpp) + `onKey()` (app.cpp) +
  map in **both** entry points (`main.cpp` SDL_Keycode, `xmain.cpp`
  KeySym) + add a line to `helpLines()` (app.cpp) and `printControls()`.
- **New maze algorithm:** add to `MazeAlgo` (maze.hpp), implement in
  `Maze::generate()` (maze.cpp), name in `mazeAlgoName()`; verify
  connectivity with a flood-fill test.
- **New post-process effect:** extend the fragment shader in `postfx.cpp`
  (boot/power-off/CRT all live there); drive it with a uniform set in
  `PostFX::end()`.
- **Asset format changes:** keep `tools/generate_assets.py` and
  `texture-requirements.md` in sync with the loader in `texture.cpp` /
  `text.cpp`.
- **Docs policy:** README stays short (screenshots + quick start + links);
  detailed build/test/integration/config content lives in `docs/`. Keep the
  two in sync when commands or flags change. README imagery lives in
  `docs/screenshots/`; regenerate with `--shot`/`--seq` + ffmpeg (BMP→PNG,
  montages via `-pattern_type glob ... tile=`). **Write `screensaver.cfg`
  before each screenshot run** — runtime flags persist on exit and pollute
  the next run's theme/toggles.
