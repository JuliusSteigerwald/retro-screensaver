# Configuration & custom assets

## screensaver.cfg

Created on first exit, reloaded on every startup, rewritten on every exit —
edit it while the app is not running. Flat `key=value` lines, tolerant parser.
The XScreenSaver hack resolves it relative to the executable (path
configurable via `App::setConfigPath`).

| Key | Meaning | Default |
|-----|---------|---------|
| `theme` | color theme index 0-4 (Classic 95, Vaporwave, Matrix, Sunset, Mono) | 0 |
| `algo` | maze algorithm 0-3 (backtracker, Prim, Kruskal, binary tree) | 0 |
| `crt` | CRT shader on/off | 1 |
| `minimap` | self-drawing minimap on/off | 1 |
| `chaos` | chaotic camera on/off | 0 |
| `vapor` | vaporwave lighting on/off | 0 |
| `random_theme` | 1 = random theme + algorithm every launch | 0 |
| `maze_size` | starting maze size: 12, 16 or 20 | 12 |

Runtime command-line flags (see [BUILDING.md](BUILDING.md)) override these for
one run — and are then persisted on exit, so write the file before a
screenshot run if you need deterministic output.

## Textures & posters

```
assets/textures/{wall,floor,ceiling}.png   tiling grayscale modulation maps
assets/pictures/*.png                      wall posters (any name; square best)
assets/font/terminal.png                   help-overlay font atlas (layout spec:
                                           texture-requirements.md §2.3)
tools/generate_assets.py                   regenerates the starter set
                                           (pure stdlib Python, no PIL;
                                           OVERWRITES the files above)
```

- **Wall/floor/ceiling textures** are grayscale modulation maps multiplied
  with the theme color. Constraints (seamless tiling, light-gray values) are
  specified in [texture-requirements.md](../texture-requirements.md).
- **Posters:** the app packs every PNG in `assets/pictures/` into a runtime
  texture atlas at startup (alphabetical order). Drop your own images
  (AI-generated or otherwise) into that folder — they are picked up on the
  next launch, no code changes. Posters hang on both faces of a wall,
  aspect-preserved, at ~7% of wall segments by default (`--pics 0..1`
  overrides).
- **Missing/corrupt assets never crash the app**: it warns and falls back
  (white texture, no posters, disabled overlay).

To generate new assets with an LLM, hand it
[texture-requirements.md](../texture-requirements.md) — it contains the
complete format specifications and constraints.
