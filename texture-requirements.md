# Texture & Image Requirements — 3D Maze Screensaver

**Purpose of this document:** hand this file to another LLM (image-generation
model or coding agent) and it should be able to produce all required asset
files correctly, without any other context. The produced files are dropped
into the project's `assets/` directory and are picked up automatically on the
next launch — no code changes needed.

---

## 1. Project context

This is a recreation of the Windows 95 "3D Maze" screensaver, written in
C++20 / OpenGL 3.3 (core profile) / SDL2. A procedurally generated maze is
rendered with flat-shaded, textured walls, a first-person camera flying
through the corridors, distance fog, and five switchable color themes
(Classic 95, Vaporwave, Matrix, Sunset, Mono). The aesthetic target is
**late-90s computer graphics**: flat colors, bold shapes, chunky pixels,
clipart energy — think Windows 95 icons, screensavers, and demo-scene
textures, not modern photorealism.

Two kinds of image assets are consumed:

1. **Tiling surface textures** — grayscale "modulation maps" multiplied with
   the theme colors to give walls/floor/ceiling subtle surface detail.
2. **Wall posters** — full-color fun images hung on random walls (~7% of wall
   segments), like pictures on a gallery wall.

---

## 2. Deliverables (exact files)

### 2.1 Tiling textures — fixed filenames, fixed location

| File | Used for | Size |
|------|----------|------|
| `assets/textures/wall.png` | wall surfaces | 256×256 (512×512 also fine) |
| `assets/textures/floor.png` | floor | 256×256 |
| `assets/textures/ceiling.png` | ceiling | 256×256 |

These three filenames are **hard-coded**. If a file is missing, that surface
silently falls back to plain untextured color — so all three must exist.

### 2.2 Wall posters — any filenames, fixed location

| Location | Notes |
|----------|-------|
| `assets/pictures/*.png` | any number of files, any names, lowercase `.png` extension (case-sensitive) |

- Only the **top level** of `assets/pictures/` is scanned (no subdirectories).
- Recommended: **256×256, square**. Any size is accepted (see §4.2), but
  square images avoid letterboxing.
- Recommended count: **8–24 images**. The atlas auto-sizes as a near-square
  grid (cols = ceil(√n)); keep it under ~64 to bound memory.
- Atlas order = **alphabetical filename sort** (cosmetic only).
- Current starter set (for reference, feel free to replace or extend):
  `smiley.png`, `duck.png`, `pizza.png`, `cat.png`, `skull.png`, `ghost.png`,
  `star.png`, `fish.png`, `error95.png` (a Win95-style "MAZE.DLL NOT FOUND"
  error dialog).

**Format for all files:** PNG, 8-bit per channel, RGB or RGBA both accepted
(the loader converts everything to RGBA). Keep each file under ~1 MB.

### 2.3 Help-overlay font atlas — fixed filename, fixed format

| File | Format |
|------|--------|
| `assets/font/terminal.png` | 256×192 PNG, white glyphs on opaque black |

The on-screen help overlay (green terminal style) samples this atlas. If you
restyle the font, you must keep the exact layout or the text will render as
garbage:

- Grid of **8 columns × 6 rows** of **32×32 px cells** (256×192 total).
- Cell (col, row) holds the character at index `row*8 + col` of this exact
  charset string (must match `kCharset` in `src/text.cpp`):

  ```
   ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.:/()!?
  ```

  (index 0 is the space character, so cell (0,0) stays blank)
- Each glyph is a **5×7 pixel font drawn at 4× scale** (20×28 px), placed at
  offset **(4, 0)** within its 32×32 cell — i.e. the cell represents an 8×8
  font-pixel cell with the glyph in the top-left 5×7 font pixels plus one
  column of left padding.
- Glyphs **white (255,255,255)** on **opaque black (0,0,0)**; the shader uses
  the red channel as an intensity mask and tints it phosphor green
  (`RGB(89,255,128)`-ish). Anti-aliased gray edge pixels are fine and give
  softer glyphs.
- Regenerate the reference atlas with `python3 tools/generate_assets.py`
  (writes `assets/font/terminal.png`) if you want a starting point to modify.

---

## 3. Hard technical requirements (violating these breaks rendering)

### 3.1 Tiling textures (`assets/textures/*.png`)

1. **Must be seamlessly tileable in BOTH axes.** The texture repeats with
   `GL_REPEAT` across large surfaces; visible seams at the edges will show as
   a grid of discontinuities. Any pattern element crossing an edge must
   continue on the opposite edge.
2. **Must be light gray, near-white.** These are *modulation maps*: the
   shader computes `finalColor = themeColor × textureColor × lighting`.
   - Base tone: RGB **220–245** per channel (roughly #DCE0–#F5F5).
   - Pattern lines/details: RGB **185–210** (subtle darker lines only).
   - Optional per-pixel noise: **±5** brightness.
   - **Do not** use saturated colors or dark tones — they multiply with the
     theme color and will muddy or blacken every surface in every theme.
3. Grayscale (R=G=B) is strongly preferred so all five color themes tint
   cleanly.
4. Keep detail **subtle and low-contrast** — the texture tiles every 2 world
   units, so busy patterns turn into visual noise at distance.

### 3.2 Wall posters (`assets/pictures/*.png`)

1. **Alpha channel is ignored** (the shader samples RGB only). Backgrounds
   must be **opaque** — transparent regions render as whatever RGB happens to
   be there (usually black).
2. **Design for square.** Non-square images are aspect-fit into a 256×256
   tile and letterboxed with dark slate `RGB(24,24,32)` (#181820) bars.
   Keep important content centered if you deliver non-square images.
3. **Bold, high-contrast, readable at a glance.** Posters appear as
   2.56×2.56-world-unit squares on walls, typically viewed from 2–10 units
   away, often at an angle, sometimes through fog (fog starts ~4.4 units,
   fully opaque ~20 units). Fine detail will not survive; big shapes and
   strong silhouettes will.
4. Avoid thin 1px lines and small text — they shimmer and blur. If using
   text, make it large and blocky.

---

## 4. How the assets are used (technical summary)

### 4.1 Tiling textures
- Loaded at startup, uploaded with mipmaps + linear filtering, `GL_REPEAT`.
- UVs are world-space: one texture tile per **2.0 world units** on every
  surface (walls, floor, ceiling).
- Multiplied with the active theme's surface color (see palette in §5), then
   lit and fogged. A vaporwave lighting mode can additionally re-grade plain
   surfaces with an animated pink/cyan gradient (posters are excluded from
   the re-grade so they stay recognizable).

### 4.2 Posters
- At startup, every `assets/pictures/*.png` is decoded, bilinear-scaled
  (aspect-preserved) into a 256×256 tile, letterboxed with #181820 if
  non-square, and packed into a single atlas texture (grid auto-sized).
- When a maze is generated, each wall segment independently gets a poster
  with **7% probability** (configurable at runtime via `--pics 0..1`).
- A poster is a square quad (2.56 × 2.56 world units) centered on the wall at
  height 1.7 (walls are 4.0 wide × 3.2 high), offset 0.03 units off the wall
  surface, emitted on **both faces** of the wall. Posters render slightly
  emissive (brighter than the surrounding wall) and are still affected by
  distance fog.

---

## 5. Style guide & palette

**Aesthetic:** Windows-95-era clipart / icon art. Flat fills, bold dark
outlines (2–4 px at 256×256), limited palettes, slight pixel-chunkiness is a
feature, not a bug. Humor welcome — this is a screensaver.

**Theme palette** (posters should harmonize with at least the Classic 95 and
Vaporwave themes, since those are the defaults people see):

| Theme | Wall | Floor | Ceiling | Accent colors |
|-------|------|-------|---------|---------------|
| Classic 95 (default) | `#C7C7CC` | `#333847` | `#2B3040` | pink `#FF4D99`, cyan `#33E6FF` |
| Vaporwave | `#D973A6` | `#1A0A2E` | `#170A29` | pink `#FF4D99`, cyan `#33E6FF` |
| Matrix | `#40BF59` | `#051408` | `#050F08` | green `#4DFF66` |
| Sunset | `#F29E52` | `#47241A` | `#33171A` | orange `#FF8033`, purple `#9933CC` |
| Mono | `#CCCCD1` | `#2E2E33` | `#242429` | white/gray |

Fog/background is near-black in all themes, so posters with dark backgrounds
need bright subjects to stand out.

**Content ideas that fit the project** (pick any, invent more):
- Retro-computing humor: error dialogs, "PC LOAD LETTER", floppy disks,
  CRT monitors, blue screens (parody), clippy-style paperclips
- 90s clipart: smileys, animals, food, space themes, geometric shapes
- Maze/meta jokes: arrows, "YOU ARE HERE", exit signs, treasure chests,
  minotaurs, cheese (maze + mouse)
- Vaporwave-adjacent: statues, palm trees, grids, cassettes — but keep them
  flat and readable, not photoreal
- Pixel-art mascots, high-score screens, "insert coin" motifs

---

## 6. Acceptance checklist

Before delivering, verify each file:

- [ ] All three `assets/textures/*.png` exist with the exact filenames.
- [ ] Tiling textures are seamless on all four edges (test: tile the image
      2×2 in any viewer and look for discontinuities).
- [ ] Tiling textures are light gray (base ~220–245), low contrast, grayscale.
- [ ] Every poster is a valid PNG, opaque background, readable when scaled
      down to ~64×64 (squint test: can you still tell what it is?).
- [ ] Posters look correct at 256×256 and harmonize with the palette above.
- [ ] Filenames use lowercase `.png`; no subdirectories under
      `assets/pictures/`.

**How to see the result in the app** (from the project root):

```sh
make
./screensaver --shot /tmp/check.bmp --frames 300 --pics 1 --no-crt
# ^ every wall gets a poster: verifies all images load, orient correctly,
#   and are readable. Convert /tmp/check.bmp to PNG to view.
./screensaver        # interactive: posters appear on ~7% of walls, press N
                     # for a new maze, T to cycle themes
```

---

## 7. Notes & gotchas

- `tools/generate_assets.py` in the project **regenerates and overwrites**
  the starter set. Do not run it after adding custom images that reuse the
  starter filenames (or back them up first).
- The app tolerates missing/corrupt files gracefully (warns on stdout and
  falls back), but a broken `wall.png`/`floor.png`/`ceiling.png` silently
  disables that surface's texture — always check the startup log line
  `[textures] picture atlas: N x M tiles, K pictures` to confirm your images
  were found (K should equal your poster count).
- Image orientation: posters are displayed upright; the loader handles the
  PNG-to-OpenGL row-order flip internally. Deliver images in normal
  top-row-first orientation.
