"""Remove the black silhouette outline from character sprites.

Bowser's sprite art has carried a pure-black outline ring since the very first
recreation of the watchface (it is baked into the art itself, not added by a
later commit), so restoring an older version from history does not get rid of
it. The user wants the black border gone from Mario, Luigi, Bowser and Peach;
Mario/Luigi/Peach were restored to their pre-outline sprites from git, which
have body-coloured borders, so for Bowser the ring has to be removed from the
current art directly.

The ring is exactly the set of opaque pure-black cells that border transparency
(the silhouette border). Each such cell is recoloured to the most common
opaque non-black colour among its 4-neighbours (8-neighbours as fallback), so
the silhouette keeps its size and ends up with a clean body-coloured edge,
consistent with the other characters. Interior black (eyes, mouth) is untouched
because it never borders transparency.

Usage: python3 tools/strip_black_outline.py [character ...]   (default: bowser)
"""
from PIL import Image
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, '..', 'resources', 'images')
POSES = ['normal', 'jump']
TIERS = ['', '_144', '_180']


def strip(im):
    im = im.convert('RGBA')
    px = im.load()
    W, H = im.size

    def op(x, y):
        return 0 <= x < W and 0 <= y < H and px[x, y][3] > 0

    def is_black_ring(x, y):
        if not op(x, y) or px[x, y][:3] != (0, 0, 0):
            return False
        return not (op(x - 1, y) and op(x + 1, y) and op(x, y - 1) and op(x, y + 1))

    targets = [(x, y) for y in range(H) for x in range(W) if is_black_ring(x, y)]
    order4 = [(1, 0), (-1, 0), (0, 1), (0, -1)]
    order8 = order4 + [(1, 1), (1, -1), (-1, 1), (-1, -1)]
    n = 0
    for (x, y) in targets:
        counts = {}
        for dx, dy in order4:
            nx, ny = x + dx, y + dy
            if op(nx, ny) and px[nx, ny][:3] != (0, 0, 0):
                c = px[nx, ny][:3]
                counts[c] = counts.get(c, 0) + 1
        if not counts:
            for dx, dy in order8:
                nx, ny = x + dx, y + dy
                if op(nx, ny) and px[nx, ny][:3] != (0, 0, 0):
                    c = px[nx, ny][:3]
                    counts[c] = counts.get(c, 0) + 1
        if not counts:
            continue
        best = max(counts.items(), key=lambda kv: kv[1])[0]
        px[x, y] = best + (255,)
        n += 1
    return im, n


def main(chars):
    for c in chars:
        for p in POSES:
            for t in TIERS:
                path = os.path.join(IMG, f'{c}_{p}{t}.png')
                if not os.path.exists(path):
                    continue
                im, n = strip(Image.open(path))
                im.save(path)
                print(f'{os.path.basename(path)}: {n} outline cells -> interior colour')


if __name__ == '__main__':
    main(sys.argv[1:] or ['bowser'])