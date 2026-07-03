#!/usr/bin/env python3
"""
render_tiles.py — extract every tile asset from SIMCITY.PRG into one PNG atlas.

The map/graphics tiles are stored in the DATA segment as 8x8-pixel, 4-bitplane
(16-colour) bitmaps, 32 bytes each, indexed by tile type ((type & 0x3FF) << 5):

    tile graphics base : 0x65CA6   (loaded address; PRG file offset 0x35CC2)
    palette (16 words) : 0x65C86   (Atari ST 0x0RGB, 3 bits per channel)

Each tile row is 4 bytes = plane0,plane1,plane2,plane3 (1 byte = 8 pixels); the
colour index of pixel x is the 4 bits (p0,p1,p2,p3) at bit (7-x). Requires Pillow.
"""

import os
import sys
import struct

try:
    from PIL import Image, ImageDraw
except ImportError:
    sys.exit("This script needs Pillow:  pip install pillow")

# loaded addresses -> PRG file offset:  fo = addr - 0x30000 + 0x1C
PRG_BASE = 0x30000
PRG_HDR = 0x1C
TILE_BASE = 0x65CA6
PAL_BASE = 0x65C86
DATA_END = 0x6D926          # end of DATA segment; tiles stop here
TILE_BYTES = 32
TILE_W = TILE_H = 8


def fo(addr):
    return addr - PRG_BASE + PRG_HDR


def st_palette(prg):
    """16 Atari ST colour words -> list of (r,g,b) 8-bit tuples."""
    words = struct.unpack(">16H", prg[fo(PAL_BASE):fo(PAL_BASE) + 32])
    pal = []
    for c in words:
        r, g, b = (c >> 8) & 7, (c >> 4) & 7, c & 7
        pal.append((r * 255 // 7, g * 255 // 7, b * 255 // 7))
    return pal


def decode_tile(prg, idx, pal):
    """Return an 8x8 RGB Pillow image for tile <idx>."""
    off = fo(TILE_BASE) + idx * TILE_BYTES
    b = prg[off:off + TILE_BYTES]
    img = Image.new("RGB", (TILE_W, TILE_H))
    px = img.load()
    for y in range(TILE_H):
        p0, p1, p2, p3 = b[y * 4], b[y * 4 + 1], b[y * 4 + 2], b[y * 4 + 3]
        for x in range(TILE_W):
            bit = 7 - x
            ci = ((p0 >> bit) & 1) | (((p1 >> bit) & 1) << 1) \
               | (((p2 >> bit) & 1) << 2) | (((p3 >> bit) & 1) << 3)
            px[x, y] = pal[ci]
    return img


def build_atlas(prg, cols=32, scale=4, grid=(40, 40, 40)):
    pal = st_palette(prg)
    count = min(0x400, (DATA_END - TILE_BASE) // TILE_BYTES)   # tiles that fit in DATA
    rows = (count + cols - 1) // cols
    cell = TILE_W * scale
    step = cell + 1                                            # +1px separator
    W = cols * step + 1
    H = rows * step + 1
    atlas = Image.new("RGB", (W, H), grid)
    for idx in range(count):
        tile = decode_tile(prg, idx, pal).resize((cell, cell), Image.NEAREST)
        cx = (idx % cols) * step + 1
        cy = (idx // cols) * step + 1
        atlas.paste(tile, (cx, cy))
    return atlas, count, cols, rows


def main():
    prg_path = sys.argv[1] if len(sys.argv) > 1 else \
        os.path.join(os.path.dirname(__file__), "simcity", "SIMCITY.PRG")
    out = sys.argv[2] if len(sys.argv) > 2 else \
        os.path.join(os.path.dirname(__file__), "maps", "tiles.png")
    scale = int(sys.argv[3]) if len(sys.argv) > 3 else 4
    cols = int(sys.argv[4]) if len(sys.argv) > 4 else 32

    prg = open(prg_path, "rb").read()
    os.makedirs(os.path.dirname(out), exist_ok=True)
    atlas, count, cols, rows = build_atlas(prg, cols=cols, scale=scale)
    atlas.save(out)
    print("Wrote %d tiles (%dx8x8, 16 colours) as a %dx%d grid -> %s (%dx%d px)"
          % (count, count, cols, rows, out, atlas.width, atlas.height))


if __name__ == "__main__":
    main()
