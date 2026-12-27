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

That remap has one side effect: Yoshi's belly and eyes are white in the colour
art too, so once the body turns white they merge with it and the shapes vanish.
interior_detail() therefore draws a 1-logical-pixel black contour around every
body-coloured cell that borders an embedded white region (belly, eyes), giving
the B/W viewer readable shapes and patterns inside the white silhouette.
"""
from PIL import Image
import os

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, '..', 'resources', 'images')
CHARS = ['yoshi', 'toad', 'peach']
POSES = ['normal', 'jump']

WHITE = (255, 255, 255)
BLACK = (0, 0, 0)
# per-character palette remaps applied before the border recolour; Toad's
# orange collar/feet would map to white by luminance on B/W screens and merge
# into the white cap, so they become black there to keep the shape readable.
# Peach's dress/shoes are remapped to black so the B/W silhouette shows a
# dark body under a white hair/face/crown head.
REMAPS = {
    'yoshi': {(0, 170, 0): WHITE},
    'toad': {(255, 170, 85): BLACK},
    'peach': {(200, 40, 120): BLACK, (160, 0, 60): BLACK},
}
# character sheets are designed on an 18x18 logical grid (16x16 body plus the
# 1-logical-pixel outline ring); interior contours are computed on that grid.
# Peach has no outline ring and uses a plain 16x16 logical grid.
LOGICAL = 18
LOGICAL_BY_CHAR = {'peach': 16}


def interior_detail(im, logical=LOGICAL):
    """Draw 1-logical-pixel black contours around embedded white regions.

    Yoshi's B/W variant remaps his green body to white; his belly and eyes are
    white in the colour art as well, so without extra lines they merge with the
    body into one blank shape. Every body-coloured cell that 4-borders an
    embedded white cell becomes opaque black here, which traces the belly, eye
    and mouth shapes as visible contours inside the white silhouette.

    The contour is computed on the logical grid recovered from the
    nearest-neighbour-upscaled image (one sample per logical cell centre) and
    painted back block-exact, so lines stay exactly 1 logical pixel wide.
    """
    px = im.load()
    W, H = im.size
    pal = im.getpalette()
    entries = [tuple(pal[i * 3:i * 3 + 3]) for i in range(len(pal) // 3)]
    gi = entries.index((0, 170, 0))          # body green
    wi = entries.index((255, 255, 255))     # belly / eye white
    blacks = [i for i, e in enumerate(entries) if e == (0, 0, 0)]
    ki = blacks[1] if len(blacks) > 1 else blacks[0]  # opaque black

    def at(lx, ly):
        # centre sample of a logical cell; exact for nearest-neighbour upscale
        sx = min(((2 * lx + 1) * W) // (2 * LOGICAL), W - 1)
        sy = min(((2 * ly + 1) * H) // (2 * LOGICAL), H - 1)
        return px[sx, sy]

    detail = []
    for ly in range(logical):
        for lx in range(logical):
            if at(lx, ly) != gi:
                continue
            for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                ny, nx = ly + dy, lx + dx
                if 0 <= ny < LOGICAL and 0 <= nx < LOGICAL and at(nx, ny) == wi:
                    detail.append((lx, ly))
                    break

    # paint each detail cell block-exact: physical range [ceil(l*L/W) boundaries]
    for lx, ly in detail:
        x0 = -(-lx * W // logical)
        x1 = min(-(-(lx + 1) * W // logical) - 1, W - 1)
        y0 = -(-ly * H // logical)
        y1 = min(-(-(ly + 1) * H // logical) - 1, H - 1)
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                px[x, y] = ki
    return len(detail)


def bw_variant(src, dst, remap=None, interior=False, logical=LOGICAL):
    im = Image.open(src).convert('P')
    pal = im.getpalette()
    entries = [tuple(pal[i * 3:i * 3 + 3]) for i in range(len(pal) // 3)]
    n_detail = interior_detail(im, logical=logical) if interior else 0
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
    return changed, n_detail


def main():
    for char in CHARS:
        remap = REMAPS.get(char)
        for pose in POSES:
            name = f'{char}_{pose}_144'
            logical = LOGICAL_BY_CHAR.get(char, LOGICAL)
            n, d = bw_variant(os.path.join(IMG, name + '.png'),
                              os.path.join(IMG, name + '_bw.png'), remap,
                              interior=(char == 'yoshi'), logical=logical)
            extra = f', {d} interior contour cells -> black' if d else ''
            print(f'wrote {name}_bw.png ({n} outline cells -> white{extra})')


if __name__ == '__main__':
    main()
