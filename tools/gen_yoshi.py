#!/usr/bin/env python3
"""Generate the six Yoshi sprites (normal/jump x base/_144/_180 tiers).

Design: 16x16 logical body grid, side-view facing right, modelled on the
user's reference crop (green head/snout, white eye with black pupil, orange
back patches, white belly, orange feet). A 1-logical-pixel opaque-black
outline ring is added around the body (same convention as all other
characters), giving an 18x18 logical image that is nearest-neighbour
upscaled to the physical tier sizes: 67x67 (emery/gabbro), 47x47 (144
screens), 54x54 (180 screens).

Palette index 0 is transparent black; opaque black (outline/pupil) is a
separate later palette entry, exactly like the other character sheets.
"""
from PIL import Image
import os

OUT = os.path.join(os.path.dirname(__file__), '..', 'resources', 'images')

# symbol -> RGB; '.' = transparent
COLORS = {
    'G': (0, 170, 0),    # body green
    'W': (255, 255, 255),  # eye / belly
    'K': (0, 0, 0),       # pupil
    'O': (255, 85, 0),    # saddle patches / feet
    'R': (255, 0, 0),     # tongue (jump only)
}
# canonical palette order: 0 transparent, then opaque entries in this order
ORDER = ['K', 'G', 'W', 'O', 'R']

NORMAL = [
    ".......GGGG.....",
    "......GWWKG.....",
    ".....GGWKGGGGG..",
    "...GGOOGGGGGGGG.",
    "..GGOGGGGGGGGGGG",
    "..GGOGGGGGGGGG..",
    "...GGGGGWWWWW...",
    "..GGGGGGWWWWW...",
    "..GGOGGGGWWWW...",
    ".GGOOOGGGWWWW...",
    ".GGOOOGGGGGGGG..",
    ".GGOGGGGGGGG....",
    "..GGGGGGGG......",
    "..GG......GG....",
    "..OO......OO....",
    "..OO......OO....",
]

JUMP = [
    ".......GGGG.....",
    "......GWWKG.....",
    ".....GGWKGGGGG..",
    "...GGOOGGGGGGGG.",
    "..GGOGGGGGGGGGR.",
    "..GGOGGGGGGGGRRR",
    "...GGGGGWWWWW...",
    "..GGGGGGWWWWW...",
    "..GGOGGGGWWWW...",
    ".GGOOOGGGWWWW...",
    "GGGOOGGGGGGG....",
    "GGGGGGGGGGG.....",
    "GG..........GG..",
    "OOO........OOO..",
    "OOO........OOO..",
    "................",
]

def check(grid, name):
    assert len(grid) == 16, f'{name}: {len(grid)} rows'
    for i, row in enumerate(grid):
        assert len(row) == 16, f'{name} row {i}: {len(row)} cols'
        for ch in row:
            assert ch in COLORS or ch == '.', f'{name} row {i}: bad symbol {ch!r}'

def add_outline(grid):
    """18x18 opaque-black 4-neighbour outline around the 16x16 body.

    The ring must be tested against an immutable copy of the body mask:
    checking neighbours in `out` while mutating it in scan order makes
    every fresh ring cell seed its scan-order successor, so whole rows
    cascade into solid black (the bug that turned Yoshi into a blob).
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
    index = {'K': 1, 'G': 2, 'W': 3, 'O': 4, 'R': 5}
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
    for pose, grid in (('normal', NORMAL), ('jump', JUMP)):
        im = image_for(add_outline(grid))
        for suffix, phys in tiers(im).items():
            path = os.path.join(OUT, f'yoshi_{pose}{suffix}.png')
            phys.save(path, transparency=0)
            print('wrote', path, phys.size)

if __name__ == '__main__':
    main()