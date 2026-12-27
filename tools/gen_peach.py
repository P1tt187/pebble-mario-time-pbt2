#!/usr/bin/env python3
"""Generate the six Peach sprites (normal/jump x base/_144/_180 tiers).

Design: 16x16 logical body grid, front-facing. The structure follows the
user's Daisy reference crop (face with eyes framed by hair on both sides,
dress below), but with Peach's own identity: yellow crown on top, blonde
orange hair framing the face, skin-toned face with two black eyes, pink
dress, dark-pink shoes. Per the project border policy Peach gets NO black
outline ring (only Toad and Yoshi do), so the body is a plain 16x16 grid
nearest-neighbour upscaled to the physical tier sizes: 67x67 (emery/gabbro),
47x47 (144 screens), 54x54 (180 screens).

The Daisy reference crop had leftover background (pale strip on the left,
dark bands at the bottom); that is deliberately NOT carried over - the grid
below is clean and mirror-symmetric. Each row is written as its left half
(8 chars) and mirrored programmatically, so perfect symmetry is guaranteed.
"""
from PIL import Image
import os

OUT = os.path.join(os.path.dirname(__file__), '..', 'resources', 'images')

# symbol -> RGB; '.' = transparent
COLORS = {
    'K': (0, 0, 0),          # eyes
    'Y': (255, 255, 0),      # crown
    'O': (255, 170, 85),     # blonde hair
    'T': (255, 204, 170),    # face skin
    'P': (255, 85, 170),     # dress
    'R': (255, 0, 85),       # shoes
}
# canonical palette order: 0 transparent, then opaque entries in this order
ORDER = ['K', 'Y', 'O', 'T', 'P', 'R']

# Standing pose halves (left 8 columns, cols 0-7; mirrored to 16 by the
# script). Rows: crown spikes, crown band, hair top, hair+face with eyes,
# mouth, chin, dress, dress rows, two trouser-like dress legs with a gap,
# shoes at the bottom.
NORMAL_HALVES = [
    ".....Y.Y",   # crown spikes
    ".....YYY",   # crown band
    "....OOOO",   # hair top
    "...OO" + "TTT",   # hair sides, face
    "...OO" + "TKT",   # eyes
    "...OO" + "TTK",   # mouth (centre pair)
    "...OO" + "TTT",   # chin
    "....PPPP",   # shoulders / dress top
    "...PPPPP",   # dress
    "..PPPPPP",   # dress
    ".PPPPPPP",   # dress widest
    ".PPPPPPP",   # dress
    ".PPPPPPP",   # dress
    "....PP..",   # dress legs with centre gap
    "....PP..",   # dress legs
    "....RR..",   # shoes
]

# Jump pose: same head as NORMAL but with raised arms at the outer edge
# (rows 2-3, like the old jump sprite), and the legs splay outward toward
# the shoes at the bottom.
JUMP_HALVES = [
    ".....Y.Y",   # crown spikes
    ".....YYY",   # crown band
    "PP..OOOO",   # raised arms + hair top
    "PP." + "OOTTK",   # raised arms + eyes row
    "...OO" + "TKT",   # eyes
    "...OO" + "TTK",   # mouth (centre pair)
    "...OO" + "TTT",   # chin
    "....PPPP",   # shoulders / dress top
    "...PPPPP",   # dress
    "..PPPPPP",   # dress
    ".PPPPPPP",   # dress widest
    ".PPPPPPP",   # dress
    ".PPPPPPP",   # dress
    "...PP...",   # splayed dress legs
    "...PP...",   # splayed dress legs
    "..RR....",   # splayed shoes
]

def check(grid, name):
    assert len(grid) == 16, f'{name}: {len(grid)} rows'
    for i, row in enumerate(grid):
        assert len(row) == 16, f'{name} row {i}: {len(row)} cols'
        for ch in row:
            assert ch in COLORS or ch == '.', f'{name} row {i}: bad symbol {ch!r}'
        for x in range(8):
            assert row[x] == row[15 - x], f'{name} row {i}: not mirror-symmetric'

def mirror(halves):
    return [h + h[::-1] for h in halves]

def image_for(grid):
    """Indexed 16x16 image from a symbol grid."""
    pal = [(0, 0, 0)] + [COLORS[k] for k in ORDER]  # index 0 transparent
    index = {k: i + 1 for i, k in enumerate(ORDER)}
    im = Image.new('P', (16, 16))
    im.putpalette([c for rgb in pal for c in rgb])
    im.putdata([index[grid[y][x]] if grid[y][x] != '.' else 0
                for y in range(16) for x in range(16)])
    return im

def tiers(im):
    """Nearest-neighbour physical tiers: base 67, _144 47, _180 54."""
    return {
        '': im.resize((67, 67), Image.NEAREST),
        '_144': im.resize((47, 47), Image.NEAREST),
        '_180': im.resize((54, 54), Image.NEAREST),
    }

def main():
    normal = mirror(NORMAL_HALVES)
    jump = mirror(JUMP_HALVES)
    check(normal, 'NORMAL')
    check(jump, 'JUMP')
    os.makedirs(OUT, exist_ok=True)
    for name, grid in (('peach_normal', normal), ('peach_jump', jump)):
        im = image_for(grid)
        for suffix, phys in tiers(im).items():
            path = os.path.join(OUT, f'{name}{suffix}.png')
            phys.save(path, transparency=0)
            print(f'wrote {os.path.basename(path)} ({phys.size[0]}x{phys.size[1]})')

if __name__ == '__main__':
    main()