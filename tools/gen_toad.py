#!/usr/bin/env python3
"""Generate the six Toad sprites (normal/jump x base/_144/_180 tiers).

Design: 16x16 logical body grid, front-facing, modelled on the user's
reference crop (white mushroom cap with three red spots - centre plus both
sides). Proportions follow user feedback: the face is narrow (8 columns,
2 rows) and the vest is a 4-row band so the torso reads as a real body
part; white trouser legs and red-orange feet sit at the bottom. The normal
pose stands with the feet at the bottom like the other figures; both poses
carry the full-width arm row mid-vest, and the jump pose
splays its legs outward toward the feet. A 1-logical-pixel opaque-black outline ring is added around the body (same
convention as all other characters), giving an 18x18 logical image that
is nearest-neighbour upscaled to the physical tier sizes: 67x67
(emery/gabbro), 47x47 (144 screens), 54x54 (180 screens).

The reference crop still had leftover dark background on its left edge; that
is deliberately NOT carried over - the grid below is clean and symmetric.
"""
from PIL import Image
import os

OUT = os.path.join(os.path.dirname(__file__), '..', 'resources', 'images')

# symbol -> RGB; '.' = transparent
COLORS = {
    'W': (255, 255, 255),  # cap / trousers
    'K': (0, 0, 0),         # outline ring, eyes, mouth
    'R': (255, 0, 0),       # cap spots
    'O': (255, 170, 85),    # vest / feet
    'T': (255, 204, 170),   # face skin
}
# canonical palette order: 0 transparent, then opaque entries in this order
ORDER = ['K', 'W', 'R', 'O', 'T']

# Standing pose: narrow 2-row face (rows 7-8), 4-row vest with the
# full-width arm row at row 10 (taken over from the jump pose), white
# trouser legs with a gap between them (rows 13-14), feet at the bottom
# (row 15).
NORMAL = [
    "....WWWWWWWW....",
    "..WWWWWWWWWWWW..",
    ".WWWWWWWWWWWWWW.",
    ".WWWWWRRRRWWWWW.",
    "RRWWWWRRRRWWWWRR",
    "RRWWWWRRRRWWWWRR",
    "RRWWWWWWWWWWWWRR",
    "....TKTTTTKT....",
    "....TTTKKTTT....",
    "..OOOOOOOOOOOO..",
    "OOOOOOOOOOOOOOOO",
    "..OOOOOOOOOOOO..",
    "..OOOOOOOOOOOO..",
    "....WWW..WWW....",
    "....WWW..WWW....",
    "....OOO..OOO....",
]

# Jump pose: same narrow face, vest and full-width arm row (row 10) as
# NORMAL, but the legs splay outward toward the feet at the bottom
# (rows 13-15).
JUMP = [
    "....WWWWWWWW....",
    "..WWWWWWWWWWWW..",
    ".WWWWWWWWWWWWWW.",
    ".WWWWWRRRRWWWWW.",
    "RRWWWWRRRRWWWWRR",
    "RRWWWWRRRRWWWWRR",
    "RRWWWWWWWWWWWWRR",
    "....TKTTTTKT....",
    "....TTTKKTTT....",
    "..OOOOOOOOOOOO..",
    "OOOOOOOOOOOOOOOO",
    "..OOOOOOOOOOOO..",
    "..OOOOOOOOOOOO..",
    "....WW....WW....",
    "...WW......WW...",
    "..OO........OO..",
]

def check(grid, name):
    assert len(grid) == 16, f'{name}: {len(grid)} rows'
    for i, row in enumerate(grid):
        assert len(row) == 16, f'{name} row {i}: {len(row)} cols'
        for ch in row:
            assert ch in COLORS or ch == '.', f'{name} row {i}: bad symbol {ch!r}'

def add_outline(grid):
    """18x18 opaque-black 4-neighbour outline around the 16x16 body.

    The ring is tested against an immutable copy of the body mask (same
    cascade-safe convention as gen_yoshi.py).
    """
    solid = [[grid[y][x] != '.' for x in range(16)] for y in range(16)]
    out = [['.'] * 18 for _ in range(18)]
    for y in range(16):
        for x in range(16):
            if solid[y][x]:
                out[y + 1][x + 1] = grid[y][x]
    for y in range(18):
        for x in range(18):
            if out[y][x] == '.':
                for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    by, bx = y - 1 + dy, x - 1 + dx
                    if 0 <= by < 16 and 0 <= bx < 16 and solid[by][bx]:
                        out[y][x] = 'K'
                        break
    return out

def image_for(grid):
    """Indexed 18x18 image from a symbol grid."""
    pal = [(0, 0, 0)] + [COLORS[k] for k in ORDER]  # index 0 transparent
    index = {k: i + 1 for i, k in enumerate(ORDER)}
    im = Image.new('P', (18, 18))
    im.putpalette([c for rgb in pal for c in rgb])
    im.putdata([index[grid[y][x]] if grid[y][x] != '.' else 0
                for y in range(18) for x in range(18)])
    return im

def tiers(im):
    """Nearest-neighbour physical tiers: base 67, _144 47, _180 54."""
    return {
        '': im.resize((67, 67), Image.NEAREST),
        '_144': im.resize((47, 47), Image.NEAREST),
        '_180': im.resize((54, 54), Image.NEAREST),
    }

def main():
    check(NORMAL, 'NORMAL')
    check(JUMP, 'JUMP')
    os.makedirs(OUT, exist_ok=True)
    for name, grid in (('toad_normal', NORMAL), ('toad_jump', JUMP)):
        im = image_for(add_outline(grid))
        for suffix, phys in tiers(im).items():
            path = os.path.join(OUT, f'{name}{suffix}.png')
            phys.save(path, transparency=0)
            print(f'wrote {os.path.basename(path)} ({phys.size[0]}x{phys.size[1]})')

if __name__ == '__main__':
    main()