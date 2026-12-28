# 3D Maze — Windows 95 screensaver, recreated in modern OpenGL

A love letter to the classic Windows 95 "3D Maze" screensaver: procedurally
generated mazes, first-person fly-through, flat-shaded textured walls — plus a
CRT shader, power-on/off animations, wall posters, a self-drawing minimap and
a vaporwave mode.

![3D Maze running with CRT shader, skull poster and minimap](docs/screenshots/hero.png)

[![CI](https://github.com/JuliusSteigerwald/retro-screensaver/actions/workflows/build.yml/badge.svg)](https://github.com/JuliusSteigerwald/retro-screensaver/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

## Quick start

**Download:** grab the latest build for Linux / Windows / macOS from
[Releases](https://github.com/JuliusSteigerwald/retro-screensaver/releases)
(CI produces them on every `v*` tag), extract, and run. Keep the `assets/`
folder next to the binary.

**Build from source (Linux):**

```sh
make            # needs g++, SDL2, libpng, OpenGL 3.3+
./screensaver   # starts flying immediately; ESC quits
```

All platforms, dependencies and command-line options:
[docs/BUILDING.md](docs/BUILDING.md)

## Controls

| Key | Action | Key | Action |
|-----|--------|-----|--------|
| ESC | quit (CRT power-off) | SPACE | pause / resume |
| N | new maze | F | fullscreen |
| A | cycle algorithm | F12 | save screenshot (BMP) |
| G | maze size 12 / 16 / 20 | H | help overlay |
| T | cycle color theme | C | CRT shader on/off |
| V | vaporwave lighting | M | minimap on/off |
| X | chaotic camera (off by default) | | |

Settings persist in `screensaver.cfg` —
[docs/CONFIGURATION.md](docs/CONFIGURATION.md).

## Screenshots

| Wall posters (drop your own PNGs into `assets/pictures/`) | Vaporwave lighting mode |
|---|---|
| ![](docs/screenshots/posters.png) | ![](docs/screenshots/vaporwave.png) |

| Green-terminal help overlay (H) — affected by the CRT shader too | Self-drawing minimap that reveals itself as you explore |
|---|---|
| ![](docs/screenshots/help.png) | ![](docs/screenshots/minimap.png) |

CRT power-on boot sequence (~1.3 s; quitting plays the reverse collapse):

![](docs/screenshots/boot-sequence.png)

## Features

- 4 maze generators (recursive backtracker, Prim, Kruskal, binary tree), 3 sizes
- 5 color themes + animated vaporwave lighting grade
- CRT shader: scanlines, curvature, chromatic aberration, vignette, flicker
- CRT power-on boot and power-off collapse animations
- Posters on ~7% of walls — replace/extend with your own PNGs, no code changes
- Self-drawing minimap (walls, passages, frontier, camera heading)
- Green-terminal help overlay, rendered through the CRT shader
- Persistent config, chaotic camera mode, F12 screenshots, PAUSED overlay

## Screensaver integration

Runs as an XScreenSaver hack on X11, and on GNOME/Wayland via an idle-watcher
script that covers **all monitors**. Windows/macOS builds are CI-verified;
native `.scr` / `.saver` integration is on the roadmap.

→ [docs/DESKTOP-INTEGRATION.md](docs/DESKTOP-INTEGRATION.md)

## Docs

- [Building & command-line options](docs/BUILDING.md)
- [Desktop integration & portability](docs/DESKTOP-INTEGRATION.md)
- [Configuration & custom assets](docs/CONFIGURATION.md)
- [Texture/poster specification](texture-requirements.md) — hand this to an
  LLM to generate matching assets

## License

MIT — see [LICENSE](LICENSE).
