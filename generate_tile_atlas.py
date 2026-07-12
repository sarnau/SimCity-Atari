#!/usr/bin/env python3
"""
generate_tile_atlas.py - Labeled PNG atlas of all 961 SimCity map tiles.

Each of the 8x8x4-plane tiles in g_tile_images (0x65ca6) is rendered and laid out
in a 4-column grid; each cell shows, in a row:  ID | name | image.
  name = TILE_TYPE enum constant if the id is a named boundary, else the tile-query
         category ("Water", "Road", "Residential", ...); the other is shown as sub-text.

Needs: SIMCITY.PRG, tile_meta.json (TILE_TYPE + query tables), Pillow.
Usage: python3 generate_tile_atlas.py [out.png]
"""
import os, json, struct, sys
from PIL import Image, ImageDraw, ImageFont

OUT  = sys.argv[1] if len(sys.argv) > 1 else "artwork/tile_atlas.png"
META = json.load(open(os.path.join(os.path.dirname(__file__),
        "../../../../private/tmp/claude-501/-Users-sarnau-Desktop-SimCity-Atari/"
        "ca4545ee-4ba7-4003-af0b-931ca3fd536b/scratchpad/tile_meta.json"))) \
       if False else json.load(open("tile_meta.json"))
TT     = {int(k): v for k, v in META["tt"].items()}
BOUNDS = META["bounds"]
NAMES  = META["names"]

PRG = open("simcity/SIMCITY.PRG", "rb").read()
HDR, TB = 28, 0x30000
def fo(m): return HDR + (m - TB)
def ru(m): return struct.unpack(">H", PRG[fo(m):fo(m) + 2])[0]

PAL = []
for i in range(16):
    w = ru(0x65c86 + i * 2)
    PAL.append(((w >> 8 & 7) * 255 // 7, (w >> 4 & 7) * 255 // 7, (w & 7) * 255 // 7))

TILE_BASE, N = 0x65ca6, 961

def tile_img(tid, scale):
    mem = TILE_BASE + tid * 32
    im = Image.new("RGB", (8, 8))
    for y in range(8):
        o = fo(mem) + y * 4
        p0, p1, p2, p3 = PRG[o], PRG[o + 1], PRG[o + 2], PRG[o + 3]
        for x in range(8):
            b = 7 - x
            c = (p0 >> b & 1) | (p1 >> b & 1) << 1 | (p2 >> b & 1) << 2 | (p3 >> b & 1) << 3
            im.putpixel((x, y), PAL[c])
    return im.resize((8 * scale, 8 * scale), Image.NEAREST)

def category(tid):
    i = 1
    t = tid & 0x3ff
    while i < len(BOUNDS) and BOUNDS[i] <= t:
        i += 1
    return NAMES[i] if i < len(NAMES) else "?"

# ---- layout -------------------------------------------------------------------
COLS = int(sys.argv[2]) if len(sys.argv) > 2 else 3
CELL_W, CELL_H = 246, 52
GAP, MARGIN, HEADER = 8, 24, 84
TSC = 5                                    # 8x8 -> 40x40
rows = (N + COLS - 1) // COLS
W = MARGIN * 2 + COLS * CELL_W + (COLS - 1) * GAP
H = HEADER + MARGIN + rows * (CELL_H + GAP) - GAP + MARGIN

BG, CELL_BG, CELL_BD = (244, 241, 234), (255, 255, 255), (223, 217, 204)
INK, DIM, ACCENT = (34, 37, 43), (128, 133, 141), (183, 111, 20)

def font(sz, bold=False):
    p = "/System/Library/Fonts/Menlo.ttc"
    try: return ImageFont.truetype(p, sz, index=1 if bold else 0)
    except Exception: return ImageFont.load_default()
F_ID, F_NAME, F_SUB, F_H1, F_H2 = font(12, True), font(13), font(10), font(28, True), font(13)

img = Image.new("RGB", (W, H), BG)
d = ImageDraw.Draw(img)
d.text((MARGIN, 20), "SimCity Atari ST", font=F_H1, fill=INK)
d.text((MARGIN, 54), f"Tile atlas  ·  {N} map tiles (8x8x4-plane, g_tile_images @0x65CA6)  ·  "
                     f"name = TILE_TYPE / query category", font=F_H2, fill=DIM)
d.line([(MARGIN, HEADER - 8), (W - MARGIN, HEADER - 8)], fill=CELL_BD, width=2)

for tid in range(N):
    r, c = divmod(tid, COLS)
    x0 = MARGIN + c * (CELL_W + GAP)
    y0 = HEADER + MARGIN + r * (CELL_H + GAP)
    d.rounded_rectangle([x0, y0, x0 + CELL_W, y0 + CELL_H], radius=5,
                        fill=CELL_BG, outline=CELL_BD, width=1)
    d.text((x0 + 10, y0 + 6), f"{tid:03d}", font=F_ID, fill=ACCENT)
    named = TT.get(tid)
    cat = category(tid)
    name = named or cat
    sub = cat if named else ""
    d.text((x0 + 54, y0 + 6), name[:22], font=F_NAME, fill=INK)
    if sub:
        d.text((x0 + 54, y0 + 24), sub[:24], font=F_SUB, fill=DIM)
    t = tile_img(tid, TSC)
    bx, by = x0 + CELL_W - 8 * TSC - 10, y0 + (CELL_H - 8 * TSC) // 2
    d.rectangle([bx - 1, by - 1, bx + 8 * TSC, by + 8 * TSC], outline=CELL_BD)
    img.paste(t, (bx, by))

img.save(OUT)
print(f"wrote {OUT}  ({W}x{H}, {N} tiles, {rows}x{COLS} grid)")
