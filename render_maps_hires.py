#!/usr/bin/env python3
"""
render_maps_hires.py — render SimCity (Atari ST) city maps using the real tile
graphics, so the output looks like the actual game map (roads, zones, buildings,
coastlines) rather than one flat colour per tile.

Combines two things recovered from the disassembly:
  * the city save-file format (see render_maps.py) — 120x100 tile map, column-major
  * the 8x8 / 4-bitplane / 16-colour tile assets (see render_tiles.py) at 0x65CA6,
    palette at 0x65C86.

Each map cell holds a tile index; drawing that cell's 8x8 tile bitmap reconstructs
the full multi-cell buildings automatically. Requires Pillow and SIMCITY.PRG.
"""

import os
import sys
import struct
import glob

try:
    from PIL import Image
except ImportError:
    sys.exit("This script needs Pillow:  pip install pillow")

CITY_BYTES = 27248
MAP_OFF = 0x0CB0
WORLD_W, WORLD_H = 120, 100
TILE = 8
PRG_BASE, PRG_HDR = 0x30000, 0x1C
TILE_BASE, PAL_BASE, DATA_END = 0x65CA6, 0x65C86, 0x6D926


# --- LZSS + city loading (same format as render_maps.py) --------------------
def lzss_decompress(data, out_len=CITY_BYTES):
    ring = bytearray(b" " * 4096); r = 4096 - 18
    out = bytearray(); flags = 0; pos = 0; n = len(data)
    while len(out) < out_len and pos < n:
        flags >>= 1
        if (flags & 0x100) == 0:
            flags = data[pos] | 0xFF00; pos += 1
        if flags & 1:
            b = data[pos]; pos += 1
            out.append(b); ring[r] = b; r = (r + 1) & 0xFFF
        else:
            lo = data[pos]; hi = data[pos + 1]; pos += 2
            src = ((hi & 0xF0) << 4) | lo
            for _ in range((hi & 0x0F) + 3):
                b = ring[src & 0xFFF]; src += 1
                out.append(b); ring[r] = b; r = (r + 1) & 0xFFF
    return bytes(out[:out_len])


def load_city(path):
    raw = open(path, "rb").read()
    data = raw if len(raw) == CITY_BYTES else lzss_decompress(raw)
    if len(data) < CITY_BYTES or data[0x41:0x49] != b"CITYMCRP":
        return None
    name = data[2:22].split(b"\x00")[0].decode("latin-1", "replace").strip()
    return data, name


# --- tile assets (same format as render_tiles.py) ---------------------------
def _fo(addr):
    return addr - PRG_BASE + PRG_HDR


def load_tileset(prg):
    """Return a list of pre-rendered 8x8 RGB tile images, indexed by tile type."""
    words = struct.unpack(">16H", prg[_fo(PAL_BASE):_fo(PAL_BASE) + 32])
    pal = [((c >> 8 & 7) * 255 // 7, (c >> 4 & 7) * 255 // 7, (c & 7) * 255 // 7) for c in words]
    count = (DATA_END - TILE_BASE) // 32
    tiles = []
    base = _fo(TILE_BASE)
    for idx in range(count):
        b = prg[base + idx * 32: base + idx * 32 + 32]
        img = Image.new("RGB", (TILE, TILE))
        px = img.load()
        for y in range(TILE):
            p0, p1, p2, p3 = b[y * 4], b[y * 4 + 1], b[y * 4 + 2], b[y * 4 + 3]
            for x in range(TILE):
                bit = 7 - x
                ci = ((p0 >> bit) & 1) | (((p1 >> bit) & 1) << 1) \
                   | (((p2 >> bit) & 1) << 2) | (((p3 >> bit) & 1) << 3)
                px[x, y] = pal[ci]
        tiles.append(img)
    return tiles


# --- compose a map ----------------------------------------------------------
def render_map(city_bytes, tiles, scale=1):
    words = struct.unpack(">%dH" % (WORLD_W * WORLD_H), city_bytes[MAP_OFF:MAP_OFF + 24000])
    ntiles = len(tiles)
    img = Image.new("RGB", (WORLD_W * TILE, WORLD_H * TILE))
    for x in range(WORLD_W):                     # column-major: tile[x][y]
        base = x * WORLD_H
        for y in range(WORLD_H):
            t = words[base + y] & 0x3FF
            if t < ntiles:
                img.paste(tiles[t], (x * TILE, y * TILE))
    if scale != 1:
        img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
    return img


def main():
    here = os.path.dirname(__file__)
    src = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "simcity")
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, "maps", "hires")
    scale = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    prg_path = os.path.join(src, "SIMCITY.PRG")
    if not os.path.exists(prg_path):
        sys.exit("SIMCITY.PRG not found in %s (needed for the tile graphics)" % src)

    tiles = load_tileset(open(prg_path, "rb").read())
    os.makedirs(out, exist_ok=True)
    files = sorted(glob.glob(os.path.join(src, "*.CTY")) + glob.glob(os.path.join(src, "*.cty")) +
                   glob.glob(os.path.join(src, "*.PSN")) + glob.glob(os.path.join(src, "*.psn")))
    ok = 0
    for path in files:
        stem, ext = os.path.splitext(os.path.basename(path))
        loaded = load_city(path)
        if loaded is None:
            print("  SKIP  %s" % os.path.basename(path)); continue
        city_bytes, name = loaded
        dst = os.path.join(out, "%s_%s.png" % (stem, ext.lstrip(".").upper()))
        render_map(city_bytes, tiles, scale).save(dst)
        print("  %-14s -> %-20s %s" % (os.path.basename(path), os.path.basename(dst),
                                       "[%s]" % name if name else ""))
        ok += 1
    print("\nWrote %d map(s) at %dx%d px (tiles %dx) -> %s"
          % (ok, WORLD_W * TILE * scale, WORLD_H * TILE * scale, scale, out))


if __name__ == "__main__":
    main()
