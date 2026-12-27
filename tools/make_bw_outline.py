#!/usr/bin/env python3
"""Create white-outlined variants of the character sprites for B/W platforms.

On B/W displays (aplite, diorite, flint) the graphics stack maps every colour
but white to black, so characters whose body colour carries their silhouette
(in particular Yoshi's green) lose their outline against dark backgrounds.
Only Yoshi and Toad need the extra border; the other characters read well
without it (user decision). B/W screens are 144x168 and therefore load the
_144 tier; this script writes a white-outlined twin of those sprites: every
opaque cell that borders transparency (the silhouette border) is recoloured
to white, interior colours are untouched. main.c picks these via #ifdef PBL_BW.

The B/W stack maps colours to black or white by luminance (>=128 -> white).
Bowser reads well there because his skin/tan tones land on white and break
his body into recognisable patches. Yoshi is nearly all green (luma 122), so
on B/W he collapses into a solid black blob. His B/W variant therefore also
remaps the green body to white, which turns eyes, mouth and back patches into
black details on a white silhouette - the same "coloured parts become white"
effect Bowser gets for free, made explicit for Yoshi.
"""
from PIL import Image
import os

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, '..', 'resources', 'images')
CHARS = ['yoshi', 'toad']
POSES = ['normal', 'jump']

WHITE = (255, 255, 255)
BLACK = (0, 0, 0)
# per-character palette remaps applied before the border recolour
REMAPS = {'yoshi': {(0, 170, 0): WHITE}}


def bw_variant(src, dst, remap=None):
    im = Image.open(src).convert('P')
    pal = im.getpalette()
    entries = [tuple(pal[i * 3:i * 3 + 3]) for i in range(len(pal) // 3)]
    if remap:
        entries = [remap.get(e, e) for e in entries]
    try:
        w_idx = entries.index(WHITE)
    except ValueError:
        entries.append(WHITE)
        w_idx = len(entries) - 1
    px = im.load()
    W, H = im.size

    def is_transp(x, y):
        # outside the image counts as transparent too: the outline ring sits
        # exactly on the sprite border on straight silhouette edges
        if x < 0 or y < 0 or x >= W or y >= H:
            return True
        return px[x, y] == 0

    # recolour the whole silhouette border (every opaque cell that touches
    # transparency) to white: on B/W displays that is the character outline,
    # whatever colour the outline happens to use in the colour sprites
    changed = 0
    for y in range(H):
        for x in range(W):
            if px[x, y] != 0 and (is_transp(x - 1, y) or is_transp(x + 1, y)
                                  or is_transp(x, y - 1) or is_transp(x, y + 1)):
                px[x, y] = w_idx
                changed += 1
    flat = [c for rgb in entries for c in rgb]
    flat += [0] * (768 - len(flat))
    im.putpalette(flat)
    im.save(dst, transparency=0)
    return changed


def main():
    for char in CHARS:
        remap = REMAPS.get(char)
        for pose in POSES:
            name = f'{char}_{pose}_144'
            n = bw_variant(os.path.join(IMG, name + '.png'),
                           os.path.join(IMG, name + '_bw.png'), remap)
            print(f'wrote {name}_bw.png ({n} outline cells -> white)')


if __name__ == '__main__':
    main()
