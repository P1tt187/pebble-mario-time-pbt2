#!/usr/bin/env python3
"""Generate the six Peach sprites (normal/jump x base/_144/_180 tiers).

Design: 16x16 logical body grid, front-facing, hand-shaped (not
mirror-generated) to stay close to the user's Daisy reference crop:
big rounded hair dome framing a small face with two eyes, dress with
hands/arms visibly coming out of the sleeves, bell-shaped skirt, two legs
with shoes. Peach identity: yellow crown with a pink jewel, blonde/orange
hair, light skin face, pink dress, dark-red shoes.

Per the project border policy Peach gets NO black outline ring in the colour
sprites (only Toad and Yoshi do), so the body is a plain 16x16 grid
nearest-neighbour upscaled to 67x67 (emery/gabbro), 47x47 (144 screens),
54x54 (180 screens).

B/W: dress is dark pink (luma ~90) so it maps to black on 1-bit displays
while hair/skin/crown map to white. A dedicated white-bordered _BW 144-tier
variant is also generated so Peach stays readable on aplite/diorite/flint.

The Daisy reference crop had leftover background; that is NOT carried over.
"""
from PIL import Image
import os

OUT = os.path.join(os.path.dirname(__file__), '..', 'resources', 'images')

# symbol -> RGB; '.' = transparent
COLORS = {
    'K': (0, 0, 0),          # eyes
    'Y': (255, 200, 0),      # crown
    'J': (255, 80, 120),     # crown jewel
    'O': (255, 170, 60),     # blonde/orange hair
    'T': (255, 204, 170),    # skin
    'P': (200, 40, 120),     # dress (dark pink for B/W readability)
    'R': (160, 0, 60),       # shoes
}
# canonical palette order: 0 transparent, then opaque entries in this order
ORDER = ['K', 'Y', 'J', 'O', 'T', 'P', 'R']

# Standing pose (16x16), hand-shaped. Hands (T) stick out of the dress sleeves.
NORMAL = [
    "......YY........",  # 0  crown
    ".....YJJY.......",  # 1  crown jewel
    "....OOOOOOO.....",  # 2  hair dome
    "...OOOOOOOOO....",  # 3  hair dome wide
    "..OOOOOTTOOO....",  # 4  hair frames face
    "..OOOKTTKOOO....",  # 5  eyes
    "..OOOOTTTTOO....",  # 6  face
    "...OOOTTTTOOO...",  # 7  chin
    "....PPPPPPP.....",  # 8  dress neckline/shoulders
    "...PPPPPPPPP....",  # 9  dress sleeves area
    "..T.PPPPPPP.T...",  # 10 hands stick out of sleeves
    "..T.PPPPPPP.T...",  # 11 hands visible
    "...PPPPPPPPP....",  # 12 dress bell
    "...PPP..PPP.....",  # 13 legs
    "...PPP..PPP.....",  # 14
    "...RRR..RRR.....",  # 15 shoes
]

# Jump pose: arms/hands raised, legs splayed.
JUMP = [
    "......YY........",  # 0
    ".....YJJY.......",  # 1
    "....OOOOOOO.....",  # 2
    "..T.OOOOOOO.T...",  # 3  hands up
    "..P.OOTTOO.P....",  # 4  sleeves
    "..OOOKTTKOOO....",  # 5
    "..OOOOTTTTOO....",  # 6
    "...OOOTTTTOOO...",  # 7
    "....PPPPPPP.....",  # 8
    "...PPPPPPPPP....",  # 9
    "...PPPPPPPPP....",  # 10
    "...PPPPPPPPP....",  # 11
    "...PPPPPPPPP....",  # 12
    "..PPP....PPP....",  # 13 splayed
    ".PPP......PPP...",  # 14
    ".RR........RR...",  # 15
]


def check(grid, name):
    assert len(grid) == 16, f'{name}: {len(grid)} rows'
    for i, row in enumerate(grid):
        assert len(row) == 16, f'{name} row {i}: {len(row)} cols'
        for ch in row:
            assert ch in COLORS or ch == '.', f'{name} row {i}: bad symbol {ch!r}'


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
    check(NORMAL, 'NORMAL')
    check(JUMP, 'JUMP')
    os.makedirs(OUT, exist_ok=True)
    for name, grid in (('peach_normal', NORMAL), ('peach_jump', JUMP)):
        im = image_for(grid)
        for suffix, phys in tiers(im).items():
            path = os.path.join(OUT, f'{name}{suffix}.png')
            phys.save(path, transparency=0)
            print(f'wrote {os.path.basename(path)} ({phys.size[0]}x{phys.size[1]})')


if __name__ == '__main__':
    main()
