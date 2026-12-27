#!/usr/bin/env python3
"""Generates the starter texture/picture set for the 3D maze screensaver.

Pure stdlib (zlib + struct PNG writer), no PIL needed. Run from the project
root:  python3 tools/generate_assets.py

Outputs:
  assets/textures/{wall,floor,ceiling}.png  tiling grayscale modulation maps
  assets/pictures/*.png                     fun wall posters (flat 90s clipart)

Drop your own PNGs (AI-generated or otherwise) into assets/pictures/ to
replace or extend the set - the app packs whatever it finds into an atlas.
"""
import math
import os
import random
import struct
import zlib

W = H = 256
random.seed(95)


def new_canvas(color=(0, 0, 0, 255)):
    return [[list(color) for _ in range(W)] for _ in range(H)]


def write_png(path, canvas, w=None, h=None):
    w = w or W
    h = h or H
    raw = bytearray()
    for row in canvas:
        raw.append(0)  # filter type 0
        for px in row:
            raw.extend(bytes(px))

    def chunk(tag, data):
        return (struct.pack('>I', len(data)) + tag + data +
                struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff))

    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)  # 8-bit RGBA
    png = (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) +
           chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b''))
    with open(path, 'wb') as f:
        f.write(png)
    print('wrote', path)


def px(c, x, y, color):
    if 0 <= x < W and 0 <= y < H:
        c[y][x] = list(color)


def fill_rect(c, x0, y0, x1, y1, color):
    for y in range(max(0, int(y0)), min(H, int(y1))):
        for x in range(max(0, int(x0)), min(W, int(x1))):
            c[y][x] = list(color)


def fill_circle(c, cx, cy, r, color):
    for y in range(int(cy - r) - 1, int(cy + r) + 2):
        for x in range(int(cx - r) - 1, int(cx + r) + 2):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                px(c, x, y, color)


def fill_ellipse(c, cx, cy, rx, ry, color):
    for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
        for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
            if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                px(c, x, y, color)


def fill_poly(c, pts, color):
    ys = [p[1] for p in pts]
    for y in range(max(0, int(min(ys))), min(H, int(max(ys)) + 1)):
        xs = []
        n = len(pts)
        for i in range(n):
            x1, y1 = pts[i]
            x2, y2 = pts[(i + 1) % n]
            if (y1 <= y < y2) or (y2 <= y < y1):
                xs.append(x1 + (y - y1) / (y2 - y1) * (x2 - x1))
        xs.sort()
        for i in range(0, len(xs) - 1, 2):
            for x in range(int(xs[i]), int(xs[i + 1]) + 1):
                px(c, x, y, color)


def fill_arc(c, cx, cy, r, thick, a0, a1, color):
    steps = int(abs(a1 - a0) * r * 1.5) + 1
    for i in range(steps + 1):
        a = a0 + (a1 - a0) * i / steps
        fill_circle(c, cx + math.cos(a) * r, cy + math.sin(a) * r, thick, color)


def draw_line(c, x0, y0, x1, y1, color, thick=2):
    steps = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
    for i in range(steps + 1):
        t = i / steps
        fill_circle(c, x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, thick, color)


# ---------------------------------------------------------------- 5x7 font
FONT = {
    'A': ['.###.', '#...#', '#...#', '#####', '#...#', '#...#', '#...#'],
    'C': ['.####', '#....', '#....', '#....', '#....', '#....', '.####'],
    'D': ['####.', '#...#', '#...#', '#...#', '#...#', '#...#', '####.'],
    'E': ['#####', '#....', '#....', '####.', '#....', '#....', '#####'],
    'F': ['#####', '#....', '#....', '####.', '#....', '#....', '#....'],
    'K': ['#...#', '#..#.', '#.#..', '##...', '#.#..', '#..#.', '#...#'],
    'L': ['#....', '#....', '#....', '#....', '#....', '#....', '#####'],
    'M': ['#...#', '##.##', '#.#.#', '#.#.#', '#...#', '#...#', '#...#'],
    'N': ['#...#', '##..#', '#.#.#', '#.#.#', '#..##', '#...#', '#...#'],
    'O': ['.###.', '#...#', '#...#', '#...#', '#...#', '#...#', '.###.'],
    'R': ['####.', '#...#', '#...#', '####.', '#.#..', '#..#.', '#...#'],
    'S': ['.####', '#....', '#....', '.###.', '....#', '....#', '####.'],
    'T': ['#####', '..#..', '..#..', '..#..', '..#..', '..#..', '..#..'],
    'U': ['#...#', '#...#', '#...#', '#...#', '#...#', '#...#', '.###.'],
    'Y': ['#...#', '#...#', '.#.#.', '..#..', '..#..', '..#..', '..#..'],
    'X': ['#...#', '#...#', '.#.#.', '..#..', '.#.#.', '#...#', '#...#'],
    'Z': ['#####', '....#', '...#.', '..#..', '.#...', '#....', '#####'],
    '0': ['.###.', '#...#', '#..##', '#.#.#', '##..#', '#...#', '.###.'],
    '5': ['#####', '#....', '####.', '....#', '....#', '#...#', '.###.'],
    '9': ['.###.', '#...#', '#...#', '.####', '....#', '....#', '.###.'],
    '.': ['.....', '.....', '.....', '.....', '.....', '.##..', '.##..'],
    '!': ['..#..', '..#..', '..#..', '..#..', '..#..', '.....', '..#..'],
    ' ': ['.....', '.....', '.....', '.....', '.....', '.....', '.....'],
}

# Glyphs added for the terminal font atlas (help overlay).
FONT.update({
    'B': ['####.', '#...#', '#...#', '####.', '#...#', '#...#', '####.'],
    'G': ['.###.', '#...#', '#....', '#.###', '#...#', '#...#', '.###.'],
    'H': ['#...#', '#...#', '#...#', '#####', '#...#', '#...#', '#...#'],
    'I': ['#####', '..#..', '..#..', '..#..', '..#..', '..#..', '#####'],
    'J': ['..###', '...#.', '...#.', '...#.', '...#.', '#..#.', '.##..'],
    'P': ['####.', '#...#', '#...#', '####.', '#....', '#....', '#....'],
    'Q': ['.###.', '#...#', '#...#', '#...#', '#.#.#', '#..#.', '.##.#'],
    'V': ['#...#', '#...#', '#...#', '#...#', '#...#', '.#.#.', '..#..'],
    'W': ['#...#', '#...#', '#...#', '#.#.#', '#.#.#', '##.##', '#...#'],
    '1': ['..#..', '.##..', '..#..', '..#..', '..#..', '..#..', '.###.'],
    '2': ['.###.', '#...#', '....#', '...#.', '..#..', '.#...', '#####'],
    '3': ['#####', '...#.', '..#..', '...#.', '....#', '#...#', '.###.'],
    '4': ['...#.', '..##.', '.#.#.', '#..#.', '#####', '...#.', '...#.'],
    '6': ['..##.', '.#...', '#....', '####.', '#...#', '#...#', '.###.'],
    '7': ['#####', '....#', '...#.', '..#..', '..#..', '..#..', '..#..'],
    '8': ['.###.', '#...#', '#...#', '.###.', '#...#', '#...#', '.###.'],
    '-': ['.....', '.....', '.....', '.###.', '.....', '.....', '.....'],
    ':': ['.....', '.##..', '.##..', '.....', '.##..', '.##..', '.....'],
    '/': ['....#', '....#', '...#.', '..#..', '.#...', '#....', '#....'],
    '(': ['...#.', '..#..', '.#...', '.#...', '.#...', '..#..', '...#.'],
    ')': ['.#...', '..#..', '...#.', '...#.', '...#.', '..#..', '.#...'],
    '?': ['.###.', '#...#', '....#', '...#.', '..#..', '.....', '..#..'],
})

# Font atlas layout. MUST match kCharset in src/text.cpp.
# White 5x7 glyphs on black; the shader uses the red channel as a mask and
# tints it phosphor green. Each cell is 32x32 px = an 8x8 font-pixel cell
# drawn at 4x, glyph at offset (4, 0) within the cell.
CHARSET = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.:/()!?"
FONT_CELL = 32
FONT_COLS = 8


def gen_font_atlas():
    rows = (len(CHARSET) + FONT_COLS - 1) // FONT_COLS
    w = FONT_COLS * FONT_CELL
    h = rows * FONT_CELL
    c = [[[0, 0, 0, 255] for _ in range(w)] for _ in range(h)]
    for i, ch in enumerate(CHARSET):
        glyph = FONT.get(ch)
        if not glyph:
            print('WARNING: no glyph for', repr(ch))
            continue
        gx = (i % FONT_COLS) * FONT_CELL
        gy = (i // FONT_COLS) * FONT_CELL
        for ry, row in enumerate(glyph):
            for rx, bit in enumerate(row):
                if bit == '#':
                    fill_rect(c, gx + 4 + rx * 4, gy + ry * 4,
                              gx + 4 + (rx + 1) * 4, gy + (ry + 1) * 4,
                              (255, 255, 255, 255))
    return c, w, h


def text_width(text, scale, spacing=1):
    return len(text) * (5 + spacing) * scale - spacing * scale


def draw_text(c, x, y, text, color, scale=3, spacing=1):
    cx = x
    for ch in text:
        glyph = FONT.get(ch.upper())
        if glyph:
            for gy, row in enumerate(glyph):
                for gx, bit in enumerate(row):
                    if bit == '#':
                        fill_rect(c, cx + gx * scale, y + gy * scale,
                                  cx + (gx + 1) * scale, y + (gy + 1) * scale, color)
        cx += (5 + spacing) * scale


# ---------------------------------------------------------------- pictures
def pic_smiley():
    c = new_canvas((0, 128, 128, 255))
    fill_circle(c, 128, 128, 96, (20, 20, 20, 255))
    fill_circle(c, 128, 128, 88, (255, 220, 0, 255))
    fill_circle(c, 100, 105, 12, (20, 20, 20, 255))
    fill_circle(c, 156, 105, 12, (20, 20, 20, 255))
    fill_arc(c, 128, 130, 55, 7, math.radians(20), math.radians(160), (20, 20, 20, 255))
    return c


def pic_duck():
    c = new_canvas((135, 206, 235, 255))
    fill_ellipse(c, 115, 170, 85, 58, (20, 20, 20, 255))
    fill_ellipse(c, 115, 170, 78, 51, (255, 220, 0, 255))
    fill_circle(c, 175, 95, 50, (20, 20, 20, 255))
    fill_circle(c, 175, 95, 43, (255, 220, 0, 255))
    fill_poly(c, [(212, 88), (252, 100), (212, 112)], (20, 20, 20, 255))
    fill_poly(c, [(214, 92), (246, 100), (214, 108)], (255, 140, 0, 255))
    fill_circle(c, 190, 82, 7, (20, 20, 20, 255))
    fill_arc(c, 105, 165, 40, 6, math.radians(100), math.radians(260), (230, 190, 0, 255))
    return c


def pic_pizza():
    c = new_canvas((25, 25, 60, 255))
    fill_poly(c, [(64, 36), (192, 36), (128, 232)], (20, 20, 20, 255))
    fill_poly(c, [(72, 44), (184, 44), (128, 222)], (255, 200, 80, 255))
    fill_poly(c, [(64, 36), (192, 36), (186, 66), (70, 66)], (20, 20, 20, 255))
    fill_poly(c, [(72, 44), (184, 44), (179, 60), (77, 60)], (190, 120, 50, 255))
    for (x, y, r) in [(105, 95, 15), (152, 125, 15), (118, 165, 14), (138, 200, 10)]:
        fill_circle(c, x, y, r + 3, (20, 20, 20, 255))
        fill_circle(c, x, y, r, (200, 40, 40, 255))
    return c


def pic_cat():
    c = new_canvas((80, 40, 120, 255))
    fill_poly(c, [(62, 95), (52, 25), (112, 72)], (20, 20, 20, 255))
    fill_poly(c, [(194, 95), (204, 25), (144, 72)], (20, 20, 20, 255))
    fill_poly(c, [(70, 88), (63, 40), (103, 74)], (170, 170, 180, 255))
    fill_poly(c, [(186, 88), (193, 40), (153, 74)], (170, 170, 180, 255))
    fill_circle(c, 128, 145, 82, (20, 20, 20, 255))
    fill_circle(c, 128, 145, 74, (170, 170, 180, 255))
    fill_ellipse(c, 100, 130, 13, 17, (20, 20, 20, 255))
    fill_ellipse(c, 156, 130, 13, 17, (20, 20, 20, 255))
    fill_ellipse(c, 100, 130, 9, 13, (120, 220, 120, 255))
    fill_ellipse(c, 156, 130, 9, 13, (120, 220, 120, 255))
    fill_rect(c, 98, 122, 102, 140, (20, 20, 20, 255))
    fill_rect(c, 154, 122, 158, 140, (20, 20, 20, 255))
    fill_poly(c, [(120, 165), (136, 165), (128, 175)], (230, 130, 160, 255))
    for dy in (-8, 0, 8):
        draw_line(c, 40, 160 + dy, 95, 155 + dy, (240, 240, 240, 255), 1)
        draw_line(c, 161, 155 + dy, 216, 160 + dy, (240, 240, 240, 255), 1)
    return c


def pic_skull():
    c = new_canvas((10, 10, 15, 255))
    fill_rect(c, 96, 155, 160, 210, (20, 20, 20, 255))
    fill_rect(c, 102, 158, 154, 204, (235, 235, 220, 255))
    fill_ellipse(c, 128, 105, 76, 70, (20, 20, 20, 255))
    fill_ellipse(c, 128, 105, 68, 62, (235, 235, 220, 255))
    fill_circle(c, 100, 100, 22, (10, 10, 15, 255))
    fill_circle(c, 156, 100, 22, (10, 10, 15, 255))
    fill_poly(c, [(128, 128), (118, 148), (138, 148)], (10, 10, 15, 255))
    for x in (110, 122, 134, 146):
        fill_rect(c, x, 165, x + 4, 200, (10, 10, 15, 255))
    return c


def pic_ghost():
    c = new_canvas((20, 20, 60, 255))
    fill_circle(c, 128, 105, 66, (20, 20, 20, 255))
    fill_rect(c, 58, 105, 198, 185, (20, 20, 20, 255))
    fill_circle(c, 128, 105, 58, (240, 240, 255, 255))
    fill_rect(c, 66, 105, 190, 178, (240, 240, 255, 255))
    for x in (86, 128, 170):
        fill_circle(c, x, 182, 22, (20, 20, 60, 255))
    fill_ellipse(c, 105, 100, 11, 15, (20, 20, 20, 255))
    fill_ellipse(c, 151, 100, 11, 15, (20, 20, 20, 255))
    fill_circle(c, 108, 96, 4, (80, 120, 255, 255))
    fill_circle(c, 154, 96, 4, (80, 120, 255, 255))
    return c


def pic_star():
    c = new_canvas((0, 60, 30, 255))

    def star_pts(cx, cy, ro, ri, n=5):
        pts = []
        for i in range(n * 2):
            r = ro if i % 2 == 0 else ri
            a = -math.pi / 2 + i * math.pi / n
            pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
        return pts

    fill_poly(c, star_pts(128, 132, 106, 46), (20, 20, 20, 255))
    fill_poly(c, star_pts(128, 132, 96, 40), (255, 215, 0, 255))
    return c


def pic_fish():
    c = new_canvas((0, 90, 110, 255))
    fill_poly(c, [(185, 128), (245, 85), (245, 171)], (20, 20, 20, 255))
    fill_poly(c, [(190, 128), (238, 95), (238, 161)], (255, 140, 0, 255))
    fill_ellipse(c, 115, 128, 78, 50, (20, 20, 20, 255))
    fill_ellipse(c, 115, 128, 70, 42, (255, 140, 0, 255))
    fill_poly(c, [(100, 88), (130, 55), (145, 92)], (255, 140, 0, 255))
    fill_circle(c, 80, 112, 12, (255, 255, 255, 255))
    fill_circle(c, 80, 112, 6, (20, 20, 20, 255))
    draw_line(c, 150, 110, 175, 128, (200, 90, 0, 255), 3)
    draw_line(c, 150, 146, 175, 128, (200, 90, 0, 255), 3)
    for (x, y, r) in [(205, 55, 9), (228, 32, 7), (245, 14, 5)]:
        fill_circle(c, x, y, r + 2, (150, 230, 255, 255))
        fill_circle(c, x, y, r, (0, 90, 110, 255))
    return c


def pic_error95():
    c = new_canvas((0, 130, 130, 255))
    # window with classic 3D border
    fill_rect(c, 24, 56, 232, 204, (20, 20, 20, 255))
    fill_rect(c, 28, 60, 228, 200, (192, 192, 192, 255))
    fill_rect(c, 28, 60, 228, 64, (255, 255, 255, 255))
    fill_rect(c, 28, 60, 32, 200, (255, 255, 255, 255))
    fill_rect(c, 28, 196, 228, 200, (80, 80, 80, 255))
    fill_rect(c, 224, 60, 228, 200, (80, 80, 80, 255))
    # title bar
    fill_rect(c, 34, 68, 222, 88, (0, 0, 128, 255))
    draw_text(c, 42, 71, 'SYSTEM', (255, 255, 255, 255), scale=2)
    fill_rect(c, 206, 70, 218, 86, (192, 192, 192, 255))
    draw_text(c, 208, 73, 'X', (20, 20, 20, 255), scale=2)
    # warning icon
    fill_poly(c, [(64, 108), (92, 156), (36, 156)], (20, 20, 20, 255))
    fill_poly(c, [(64, 114), (86, 152), (42, 152)], (255, 220, 0, 255))
    draw_text(c, 60, 122, '!', (20, 20, 20, 255), scale=3)
    # message
    draw_text(c, 104, 114, 'MAZE.DLL', (20, 20, 20, 255), scale=2)
    draw_text(c, 104, 136, 'NOT FOUND', (20, 20, 20, 255), scale=2)
    # OK button
    fill_rect(c, 140, 168, 216, 192, (20, 20, 20, 255))
    fill_rect(c, 142, 170, 214, 190, (192, 192, 192, 255))
    fill_rect(c, 142, 170, 214, 172, (255, 255, 255, 255))
    fill_rect(c, 142, 188, 214, 190, (80, 80, 80, 255))
    draw_text(c, 164, 174, 'OK', (20, 20, 20, 255), scale=2)
    return c


# ---------------------------------------------------------------- textures
def _noise(c, amp):
    for y in range(H):
        for x in range(W):
            n = random.randint(-amp, amp)
            for ch in range(3):
                c[y][x][ch] = max(0, min(255, c[y][x][ch] + n))


def tex_wall():
    c = new_canvas((235, 235, 235, 255))
    for x in (0, 64, 128, 192):
        fill_rect(c, x, 0, x + 3, H, (198, 198, 198, 255))
        fill_rect(c, x + 3, 0, x + 5, H, (248, 248, 248, 255))
    fill_rect(c, 0, 0, W, 3, (198, 198, 198, 255))
    fill_rect(c, 0, 128, W, 131, (198, 198, 198, 255))
    _noise(c, 5)
    return c


def tex_floor():
    c = new_canvas((225, 225, 225, 255))
    for i in range(0, W, 32):
        fill_rect(c, i, 0, i + 2, H, (192, 192, 192, 255))
        fill_rect(c, 0, i, W, i + 2, (192, 192, 192, 255))
    _noise(c, 6)
    return c


def tex_ceiling():
    c = new_canvas((230, 230, 230, 255))
    for i in range(0, W, 64):
        fill_rect(c, i, 0, i + 3, H, (188, 188, 188, 255))
        fill_rect(c, 0, i, W, i + 3, (188, 188, 188, 255))
    _noise(c, 5)
    return c


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    tex_dir = os.path.join(root, 'assets', 'textures')
    pic_dir = os.path.join(root, 'assets', 'pictures')
    font_dir = os.path.join(root, 'assets', 'font')
    os.makedirs(tex_dir, exist_ok=True)
    os.makedirs(pic_dir, exist_ok=True)
    os.makedirs(font_dir, exist_ok=True)

    write_png(os.path.join(tex_dir, 'wall.png'), tex_wall())
    write_png(os.path.join(tex_dir, 'floor.png'), tex_floor())
    write_png(os.path.join(tex_dir, 'ceiling.png'), tex_ceiling())

    pics = {
        'smiley': pic_smiley,
        'duck': pic_duck,
        'pizza': pic_pizza,
        'cat': pic_cat,
        'skull': pic_skull,
        'ghost': pic_ghost,
        'star': pic_star,
        'fish': pic_fish,
        'error95': pic_error95,
    }
    for name, fn in pics.items():
        write_png(os.path.join(pic_dir, name + '.png'), fn())

    atlas, aw, ah = gen_font_atlas()
    write_png(os.path.join(font_dir, 'terminal.png'), atlas, aw, ah)


if __name__ == '__main__':
    main()
