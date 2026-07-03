#!/usr/bin/env python3
"""
render_maps.py — generate PNG images of all SimCity (Atari ST) city maps.

Reads the .CTY (uncompressed) and .PSN (LZSS-compressed scenario) save files and
renders their 120x100 tile map to a PNG, colouring each tile by its Micropolis
type. Requires Pillow (pip install pillow).

Save-file format (after decompression), all big-endian:
    0x0000  128 bytes  header: version (word), city name @+2 (20 bytes),
                        'CITYMCRP' magic @+0x41
    0x0080  6*480      history graphs (res/com/ind/crime/pollution/money)
    0x0BC0  240 bytes  scalar game state
    0x0CB0  24000      tile map: 120x100 shorts, COLUMN-major, tile[x][y] at
                       word (x*100 + y); low 10 bits (&0x3FF) = tile type.

.PSN files are LZSS-compressed (Okumura variant, 4096-byte ring buffer,
R init 4078, space fill, 12-bit position, length = (nibble)+3).
"""

import os
import sys
import struct
import glob

try:
    from PIL import Image
except ImportError:
    sys.exit("This script needs Pillow:  pip install pillow")

CITY_BYTES = 27248        # 0x6A70
MAP_OFF = 0x0CB0
WORLD_W, WORLD_H = 120, 100


# ---------------------------------------------------------------------------
# LZSS decompression (for .PSN scenario files)
# ---------------------------------------------------------------------------
def lzss_decompress(data, out_len=CITY_BYTES):
    RING = 4096
    ring = bytearray(b" " * RING)      # space-filled, per the game's decompressor
    r = RING - 18                      # write cursor init
    out = bytearray()
    flags = 0
    pos = 0
    n = len(data)
    while len(out) < out_len and pos < n:
        flags >>= 1
        if (flags & 0x100) == 0:       # 8 flag bits exhausted -> load next control byte
            flags = data[pos] | 0xFF00
            pos += 1
        if flags & 1:                  # 1 = literal byte
            b = data[pos]; pos += 1
            out.append(b)
            ring[r] = b; r = (r + 1) & 0xFFF
        else:                          # 0 = (position, length) back-reference
            lo = data[pos]; hi = data[pos + 1]; pos += 2
            src = ((hi & 0xF0) << 4) | lo
            length = (hi & 0x0F) + 3
            for _ in range(length):
                b = ring[src & 0xFFF]; src += 1
                out.append(b)
                ring[r] = b; r = (r + 1) & 0xFFF
    return bytes(out[:out_len])


def load_city(path):
    """Return (city_bytes, name) for a .CTY or .PSN file, or None if unrecognised."""
    raw = open(path, "rb").read()
    data = raw if len(raw) == CITY_BYTES else lzss_decompress(raw)
    if len(data) < CITY_BYTES or data[0x41:0x49] != b"CITYMCRP":
        return None
    name = data[2:22].split(b"\x00")[0].decode("latin-1", "replace").strip()
    return data, name


# ---------------------------------------------------------------------------
# Tile -> colour palette (classic Micropolis tile numbering)
# ---------------------------------------------------------------------------
_RANGES = [
    (0,    0,   (0xB0, 0x90, 0x50)),  # dirt / bare land
    (2,   20,   (0x20, 0x40, 0xD0)),  # water
    (21,  43,   (0x20, 0x80, 0x20)),  # woods / trees
    (44,  47,   (0x90, 0x80, 0x60)),  # rubble
    (48,  51,   (0x40, 0xA0, 0xE0)),  # flood
    (52,  55,   (0xD0, 0x40, 0xD0)),  # radioactive
    (56,  63,   (0xFF, 0x80, 0x00)),  # fire
    (64,  206,  (0x60, 0x60, 0x60)),  # roads / bridges
    (207, 222,  (0xD0, 0xD0, 0x30)),  # power lines
    (223, 238,  (0x50, 0x30, 0x20)),  # rail
    (240, 422,  (0x30, 0xE0, 0x30)),  # residential  (incl. hospital/church)
    (423, 611,  (0x30, 0x60, 0xFF)),  # commercial
    (612, 692,  (0xF0, 0xF0, 0x30)),  # industrial
    (693, 708,  (0x00, 0xA0, 0xA0)),  # seaport
    (709, 744,  (0xC0, 0xC0, 0xC0)),  # airport
    (745, 760,  (0x70, 0x40, 0x20)),  # coal power plant
    (761, 769,  (0xFF, 0x30, 0x30)),  # fire station
    (770, 778,  (0x30, 0x30, 0xA0)),  # police station
    (779, 810,  (0xD0, 0x80, 0xD0)),  # stadium
    (811, 826,  (0xFF, 0xFF, 0x40)),  # nuclear power plant
]

def _build_palette():
    pal = [(0xB0, 0x90, 0x50)] * 1024   # default = land
    for lo, hi, col in _RANGES:
        for t in range(lo, hi + 1):
            if t < 1024:
                pal[t] = col
    return pal

PALETTE = _build_palette()


# ---------------------------------------------------------------------------
# Rendering
# ---------------------------------------------------------------------------
def render_map(city_bytes, scale=4):
    tiles = struct.unpack(">%dH" % (WORLD_W * WORLD_H), city_bytes[MAP_OFF:MAP_OFF + 24000])
    img = Image.new("RGB", (WORLD_W, WORLD_H))
    px = img.load()
    for x in range(WORLD_W):            # column-major: tile[x][y] = tiles[x*100 + y]
        base = x * WORLD_H
        for y in range(WORLD_H):
            px[x, y] = PALETTE[tiles[base + y] & 0x3FF]
    if scale != 1:
        img = img.resize((WORLD_W * scale, WORLD_H * scale), Image.NEAREST)
    return img


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "simcity")
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), "maps")
    scale = int(sys.argv[3]) if len(sys.argv) > 3 else 4
    os.makedirs(out, exist_ok=True)

    files = sorted(glob.glob(os.path.join(src, "*.CTY")) +
                   glob.glob(os.path.join(src, "*.cty")) +
                   glob.glob(os.path.join(src, "*.PSN")) +
                   glob.glob(os.path.join(src, "*.psn")))
    if not files:
        sys.exit("No .CTY/.PSN files found in %s" % src)

    ok = 0
    for path in files:
        stem, ext = os.path.splitext(os.path.basename(path))
        base = stem + "_" + ext.lstrip(".").upper()   # keep extension: DETROIT.CTY -> DETROIT_CTY
        loaded = load_city(path)
        if loaded is None:
            print("  SKIP  %-14s (unrecognised / bad magic)" % os.path.basename(path))
            continue
        city_bytes, name = loaded
        dst = os.path.join(out, base + ".png")
        render_map(city_bytes, scale).save(dst)
        print("  %-14s -> %-18s  %s" % (os.path.basename(path), base + ".png",
                                        "[%s]" % name if name else ""))
        ok += 1
    print("\nWrote %d PNG(s) to %s" % (ok, out))


if __name__ == "__main__":
    main()
