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
- **CRT power-on boot sequence** — at startup the screen warms up like a real
  tube: static, a cathode dot, a stretching horizontal line, vertical
  expansion with overshoot and a white-hot flash, then settle (~1.3 s).
  Quitting (ESC / window close) plays the reverse **power-off collapse**
  (~0.6 s) before the window closes.
- **Persistent config** — settings are saved to `screensaver.cfg` on exit and
  reloaded on startup (see below), so your theme/toggles survive restarts.
  `random_theme=1` randomizes theme + algorithm on every launch.
- **PAUSED overlay** — green-terminal "PAUSED" panel while the flight is paused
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
make                    # both binaries (primary Linux dev build)
./screensaver           # interactive mode: opens a window and starts flying
```

CMake is also supported (needed for Windows/macOS and CI):

```sh
cmake -B build && cmake --build build   # ./build/screensaver (+ hack on Linux)
```

Prebuilt binaries for Linux/Windows/macOS are produced by GitHub Actions on
every push (`.github/workflows/build.yml`) and attached to Releases when you
push a `v*` tag — non-technical users can download a tarball/zip, extract,
and run; no compiler needed. Binaries resolve `assets/` relative to the
executable, so keep the folder together.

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
| ESC   | quit (plays CRT power-off, then closes) |
| N     | new maze (same algorithm, new seed) |
| A     | cycle maze algorithm and regenerate |
| G     | cycle maze size (12 / 16 / 20) |
| T     | cycle color theme |
| V     | toggle vaporwave lighting |
| C     | toggle CRT shader |
| M     | toggle minimap |
| X     | toggle chaotic camera (off by default) |
| SPACE | pause/resume flight (shows PAUSED overlay) |
| F     | toggle fullscreen |
| F12   | save screenshot BMP (timestamped, in cwd) |
| H     | toggle on-screen help (green terminal overlay) |

## Configuration (screensaver.cfg)

Created on first exit, reloaded on every startup. Key=value lines:

| Key | Meaning | Default |
|-----|---------|---------|
| `theme` | color theme index 0-4 (Classic 95, Vaporwave, Matrix, Sunset, Mono) | 0 |
| `algo` | maze algorithm 0-3 (backtracker, Prim, Kruskal, binary tree) | 0 |
| `crt` / `minimap` / `chaos` / `vapor` | feature toggles, 0/1 | 1/1/0/0 |
| `random_theme` | 1 = random theme + algorithm every launch | 0 |
| `maze_size` | starting maze size: 12, 16 or 20 | 12 |

The file is rewritten on every exit, so edit it while the app is not running.
This is also how an XScreenSaver hack (phase 2) will be configured, since it
runs without command-line arguments.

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

Options: `--theme N`, `--algo N`, `--size N`, `--pics 0..1` (poster chance),
`--vapor`, `--no-crt`, `--no-minimap`, `--no-chaos`, `--seq N`, `--show-help`,
`--paused`, `--fullscreen`, `--off-at N` (trigger power-off at frame N in
shot mode).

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
src/postfx.*     FBO + CRT fullscreen pass
src/math.hpp     minimal vec/mat helpers
src/gl.hpp       core GL prototypes via GLVND (no loader library)
```

## XScreenSaver hack (phase 2)

`make` builds two binaries from the same engine:

| Binary | Entry point | Links |
|--------|-------------|-------|
| `screensaver` | `src/main.cpp` (SDL2 window + events) | SDL2, GL, libpng |
| `maze-xscreensaver` | `src/xmain.cpp` (X11/GLX, XScreenSaver hack) | X11, GL, libpng — **no SDL, no xscreensaver libs** |

`App` and everything below it is toolkit-agnostic; only the entry points
differ. The hack accepts the standard xscreensaver arguments (`-window-id`,
`-root`, `-display`, `-fps`) and ignores the rest. Assets and
`screensaver.cfg` are resolved **relative to the executable**, so the working
directory does not matter.

### Test standalone

```sh
./maze-xscreensaver                          # own X11 window, same keys as the SDL app
./maze-xscreensaver --all-monitors            # one borderless window per monitor
./maze-xscreensaver --shot /tmp/x.bmp --frames 300
./maze-xscreensaver -fps                     # FPS to stderr every 2 s
```

`--all-monitors` enumerates monitors via RandR (falls back to one window
spanning the whole root) and runs an independent `App` + GL context per
monitor with correct per-screen aspect — this is how the idle watcher covers
every screen on Wayland, where clients cannot choose their output. Windows
are override-redirect (no decorations, cursor hidden) and SIGTERM triggers a
graceful CRT power-off on all of them.

### Install as a real screensaver hack

```sh
./tools/install-xscreensaver.sh              # no root: installs to ~/.local/bin,
                                             # prints registration steps
```

Then add one line to the `programs:` list in `~/.xscreensaver` (the script
prints the exact line), select "3D Maze" in `xscreensaver-settings`, and
preview it there. System-wide alternative (root, includes settings-GUI
metadata): `sudo install -m755 maze-xscreensaver /usr/lib/xscreensaver/` and
`sudo install -m644 tools/maze-xscreensaver.xml /usr/share/xscreensaver/config/`.

### GNOME/Wayland idle watcher (no xscreensaver needed)

On GNOME/Wayland the xscreensaver daemon cannot work (no input grabs, no
locking), so `tools/gnome-idle-screensaver.py` rebuilds the missing layer
directly on GNOME's idle-monitor D-Bus API:

```sh
./tools/gnome-idle-screensaver.py                        # saver after 5 min idle
./tools/gnome-idle-screensaver.py --saver-delay 60 --lock-delay 900
./tools/gnome-idle-screensaver.py --dry-run              # log actions only
```

It polls `org.gnome.Mutter.IdleMonitor` (verified on GNOME 51), launches
`maze-xscreensaver --all-monitors` (one borderless window per screen, via
XWayland — the SDL app cannot choose its Wayland output) when idle, and
terminates it on the first mouse/keyboard activity — SIGTERM makes every
window play its CRT power-off and exit cleanly. Use
`--app "./screensaver --fullscreen"` to run the native-Wayland SDL app
instead (single monitor only). Optional `--lock-delay N` adds a lock stage via
`loginctl lock-session`. It never launches behind an already-locked screen,
and won't relaunch after a manual ESC until you show activity. Concept
credit for the staged design: [retrosaver](https://github.com/c-premus/retrosaver)
(Debian/Ubuntu packaging only; this script is an original stdlib+gdbus
implementation). Autostart it via `~/.config/autostart/` or a systemd user
unit. Caveat: it plays the saver on idle but does not replace GNOME's lock
screen (Super+L still locks separately).

### Portability

- **Linux distros:** works anywhere with X11 + OpenGL. Build deps: g++,
  libX11 dev, libGL, libpng. Debian/Ubuntu: `libx11-dev libgl1-mesa-dev
  libpng-dev`; Fedora: `libX11-devel mesa-libGL-devel libpng-devel`; Arch:
  `libx11 libglvnd libpng` (all already installed on this machine). The hack
  links no xscreensaver libraries — the daemon just spawns it with a window
  ID, so there is no xscreensaver version dependency either.
- **Wayland caveat:** XScreenSaver is an X11 program. On Wayland sessions
  (this machine: GNOME/Wayland) it runs through XWayland but **cannot lock
  the screen** — GNOME/KDE handle locking themselves (see xscreensaver(1)).
  The hack itself runs fine; full idle-activation + locking needs an X11
  session (GNOME on Xorg, XFCE, MATE, Cinnamon, ...).
- **Windows:** the SDL app builds via CMake with a runtime GL core-function
  loader (`src/glload.cpp` — opengl32.dll only exports GL 1.1). Compilation
  is verified by the Windows CI job; runtime testing happens on a Windows
  machine. Actual Windows *screensaver* integration (`.scr` with `/s` `/c`
  `/p` arguments) is future work — a ~150-line Win32 entry point plus
  packaging.
- **macOS:** SDL app builds via CMake against the OpenGL framework; verified
  by the macOS CI job. Real integration would be a `.saver` bundle.

## License

MIT — see `LICENSE`. The assets in `assets/` are generated by
`tools/generate_assets.py` (same license); the font atlas layout is specified
in `texture-requirements.md` §2.3.

## Architecture note

`App` never touches SDL or X11 — only the two entry points (`main.cpp`,
`xmain.cpp`) do. `App::render()` renders into whatever framebuffer is bound,
which is what lets both frontends drive the same engine unchanged.
