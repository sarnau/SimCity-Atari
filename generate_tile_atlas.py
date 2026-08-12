#!/usr/bin/env python3
"""
generate_tile_atlas.py - Grouped, composite tile atlas for SimCity Atari ST.

Unlike a flat 961-cell dump, this atlas understands the tile map's STRUCTURE:

  * Multi-tile buildings (police station, stadium, airport, ...) are re-assembled
    into a single combined image.  The engine stamps a footprint row-major from a
    base tile (draw_zone_area: tile = centre-(size+1), then `for dy: for dx: id++`),
    so a size x size building = tiles base .. base+size*size-1 laid out row by row.
  * Zone families (residential / commercial / industrial) show every developed
    building composite (density x land-value grid) plus the empty zone.
  * Connection sets (roads, rail, power, water edges, forest) and animation cycles
    (drawbridges, radar, fountain, football, smoke) are shown as labelled strips.

Tiles are decoded straight from g_tile_images @0x65CA6 (8x8, 4 bit-planes) with the
in-game palette @0x65C86.  Self-contained: needs only SIMCITY.PRG + Pillow.

Usage: python3 generate_tile_atlas.py [out.png]
"""
import os, struct, sys
from PIL import Image, ImageDraw, ImageFont

OUT = sys.argv[1] if len(sys.argv) > 1 else "artwork/tile_atlas.png"

# ---- decode tiles from the binary -------------------------------------------------
PRG = open("simcity/SIMCITY.PRG", "rb").read()
HDR, TB = 28, 0x30000
def fo(m): return HDR + (m - TB)
def ru(m): return struct.unpack(">H", PRG[fo(m):fo(m) + 2])[0]

PAL = []
for i in range(16):
    w = ru(0x65c86 + i * 2)
    PAL.append(((w >> 8 & 7) * 255 // 7, (w >> 4 & 7) * 255 // 7, (w & 7) * 255 // 7))

TILE_BASE, NTILES = 0x65ca6, 961

def tile_raw(tid):
    """8x8 RGB image for one tile id (no scaling)."""
    mem = TILE_BASE + tid * 32
    im = Image.new("RGB", (8, 8))
    px = im.load()
    for y in range(8):
        o = fo(mem) + y * 4
        p0, p1, p2, p3 = PRG[o], PRG[o + 1], PRG[o + 2], PRG[o + 3]
        for x in range(8):
            b = 7 - x
            c = (p0 >> b & 1) | (p1 >> b & 1) << 1 | (p2 >> b & 1) << 2 | (p3 >> b & 1) << 3
            px[x, y] = PAL[c]
    return im

def tile_img(tid, scale):
    return tile_raw(tid).resize((8 * scale, 8 * scale), Image.NEAREST)

def composite_img(base, w, h, scale):
    """Re-assemble a w x h footprint (row-major, tile=base+dy*w+dx) into one image."""
    im = Image.new("RGB", (w * 8, h * 8))
    for dy in range(h):
        for dx in range(w):
            im.paste(tile_raw(base + dy * w + dx), (dx * 8, dy * 8))
    return im.resize((w * 8 * scale, h * 8 * scale), Image.NEAREST)

def glyph_img(words, scale):
    """Render an 8x8 map_icon8 glyph (8 words, each 0xP0P1P2P3) to an image via the palette."""
    im = Image.new("RGB", (8, 8))
    for y, wd in enumerate(words):
        p0, p1, p2, p3 = (wd >> 24) & 0xff, (wd >> 16) & 0xff, (wd >> 8) & 0xff, wd & 0xff
        for x in range(8):
            b = 7 - x
            im.putpixel((x, y), PAL[(p0 >> b & 1) | (p1 >> b & 1) << 1 | (p2 >> b & 1) << 2 | (p3 >> b & 1) << 3])
    return im.resize((8 * scale, 8 * scale), Image.NEAREST)

def scene_img(cells, scale):
    """Assemble an explicit 2D grid of tile ids (None = leave water-blue) into one image."""
    h = len(cells); w = max(len(r) for r in cells)
    im = Image.new("RGB", (w * 8, h * 8), PAL[6])     # river-blue backdrop
    for r, row in enumerate(cells):
        for c, t in enumerate(row):
            if t is not None:
                im.paste(tile_raw(t), (c * 8, r * 8))
    return im.resize((w * 8 * scale, h * 8 * scale), Image.NEAREST)

# ---- theme ------------------------------------------------------------------------
BG       = (24, 26, 32)
BAND     = (36, 40, 51)
CARD     = (32, 36, 45)
CARD_BD  = (55, 61, 74)
TILE_BD  = (70, 77, 92)
INK      = (228, 231, 236)
DIM      = (144, 151, 162)
ACCENT   = (232, 170, 66)     # amber - section titles / building names
IDCLR    = (110, 190, 205)    # teal  - tile ids

def font(sz, bold=False):
    for p in ("/System/Library/Fonts/Menlo.ttc", "/System/Library/Fonts/Monaco.ttf"):
        try: return ImageFont.truetype(p, sz, index=1 if bold else 0)
        except Exception: pass
    return ImageFont.load_default()
F_H1   = font(30, True)
F_HSUB = font(13)
F_SEC  = font(19, True)
F_NAME = font(14, True)
F_SUB  = font(11)
F_ID   = font(9)
F_SH   = font(12, True)   # sub-heading inside a section

WIDTH = 1680
PAD   = 34
GAP   = 14
_mimg = Image.new("RGB", (4, 4)); _md = ImageDraw.Draw(_mimg)
def tw(s, f):
    b = _md.textbbox((0, 0), s, font=f); return b[2] - b[0]

# ---- item model -------------------------------------------------------------------
# Each item is a dict with a 'kind'; measure() gives (w,h); draw() paints at (x,y).
# 'strip'/'subhead' are full-width blocks (always start a fresh row).

def comp(name, base, w, h, sub=None, star=False):
    return dict(kind="comp", name=name, base=base, w=w, h=h, sub=sub, star=star)

def tilecard(name, tid, sub=None):
    return dict(kind="tile", name=name, tid=tid, sub=sub)

def scene(name, cells, sub=None):
    # explicit tile grid, e.g. a multi-piece open drawbridge reconstructed from the map
    return dict(kind="scene", name=name, cells=cells, sub=sub)

def strip(label, start, end, note=None, cols=None, row_labels=None):
    # cols = frames-per-cycle: lay out exactly `cols` tiles per row so each animation
    # cell is one row and the columns line up frame-by-frame (with an f0.. header).
    # row_labels = optional text drawn to the right of each row (identifies the cell).
    return dict(kind="strip", label=label, start=start, end=end, note=note,
                cols=cols, row_labels=row_labels)

def subhead(text):
    return dict(kind="subhead", text=text)

def mmcolor(name, palidx, tiles, sub):
    # a minimap swatch (game_palette[palidx]) beside the real tiles it stands in for
    return dict(kind="mm", name=name, palidx=palidx, tiles=tiles, sub=sub)

def marker(name, letter, words):
    # one draw_sprite_map_markers glyph (map_icon8_bitmaps[28..34])
    return dict(kind="marker", name=name, letter=letter, words=words)

def load_map_markers():
    # parse the 7 sprite-marker glyphs (indices 28-34) straight from src/data.c
    import re
    try:
        txt = open("src/data.c").read()
    except OSError:
        return []
    m = re.search(r'map_icon8_bitmaps\[35\]\[8\]\s*=\s*\{(.*?)\n\};', txt, re.S)
    g = [[int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]+', r)] for r in re.findall(r'\{([^{}]*)\}', m.group(1))]
    spec = [(28, "Ship", "S"), (29, "Train", "R"), (30, "Explosion", "E"), (31, "Monster", "M"),
            (32, "Tornado", "T"), (33, "Helicopter", "H"), (34, "Airplane", "A")]
    return [marker(nm, lt, g[i]) for i, nm, lt in spec]

SC = {3: 7, 4: 6, 6: 4}          # per-footprint upscale so buildings end ~equal size
STRIP_SCALE = 4                  # 32px tiles in strips
SCENE_SCALE = 7
MM_SCALE = 6                     # 48px swatch + tiles in the minimap-colour legend

def comp_scale(w, h): return SC.get(max(w, h), 5)

def measure(it):
    if it["kind"] == "comp":
        s = comp_scale(it["w"], it["h"])
        iw, ih = it["w"] * 8 * s, it["h"] * 8 * s
        cw = max(iw + 20, tw(it["name"], F_NAME) + 20, 116)
        ch = 24 + ih + (16 if it["sub"] else 4) + 12
        return cw, ch
    if it["kind"] == "tile":
        iw = 8 * 7
        cw = max(iw + 20, tw(it["name"], F_SUB) + 16, 84)
        ch = 20 + iw + (14 if it["sub"] else 2) + 10
        return cw, ch
    if it["kind"] == "mm":
        c = 8 * MM_SCALE
        row = c + 10 + len(it["tiles"]) * (c + 4)     # swatch + arrow gap + tiles
        cw = max(row + 20, tw(it["name"], F_NAME) + 20, tw(it["sub"], F_ID) + 20, 150)
        ch = 24 + c + 16 + 12
        return cw, ch
    if it["kind"] == "marker":
        iw = 8 * 7
        cw = max(iw + 20, tw(it["name"], F_SUB) + 16, 84)
        ch = 20 + iw + 14 + 10
        return cw, ch
    if it["kind"] == "scene":
        h = len(it["cells"]); w = max(len(r) for r in it["cells"])
        iw, ih = w * 8 * SCENE_SCALE, h * 8 * SCENE_SCALE
        cw = max(iw + 20, tw(it["name"], F_NAME) + 20,
                 (tw(it["sub"], F_SUB) + 20) if it["sub"] else 0, 116)
        ch = 24 + ih + (16 if it["sub"] else 4) + 12
        return cw, ch
    if it["kind"] == "strip":
        n = it["end"] - it["start"] + 1
        cellw = 8 * STRIP_SCALE + 6           # tile + gap
        if it.get("cols"):
            per = it["cols"]
        else:
            per = max(1, (WIDTH - 2 * PAD - 20) // cellw)
        rows = (n + per - 1) // per
        fh = 15 if it.get("cols") else 0      # frame-index header
        h = 26 + fh + rows * (8 * STRIP_SCALE + 16) + 10
        return WIDTH - 2 * PAD, h
    if it["kind"] == "subhead":
        return WIDTH - 2 * PAD, 26
    return 0, 0

def draw_item(d, it, x, y):
    w, h = measure(it)
    if it["kind"] == "comp":
        s = comp_scale(it["w"], it["h"])
        iw, ih = it["w"] * 8 * s, it["h"] * 8 * s
        d.rounded_rectangle([x, y, x + w, y + h], radius=6, fill=CARD, outline=CARD_BD)
        nm = it["name"] + (" ★" if it["star"] else "")
        d.text((x + 10, y + 6), nm, font=F_NAME, fill=ACCENT if it["star"] else INK)
        bx = x + (w - iw) // 2
        by = y + 24
        img.paste(composite_img(it["base"], it["w"], it["h"], s), (bx, by))
        d.rectangle([bx - 1, by - 1, bx + iw, by + ih], outline=TILE_BD)
        if it["sub"]:
            d.text((x + 10, by + ih + 3), it["sub"], font=F_SUB, fill=DIM)
        return
    if it["kind"] == "tile":
        iw = 8 * 7
        d.rounded_rectangle([x, y, x + w, y + h], radius=5, fill=CARD, outline=CARD_BD)
        d.text((x + 8, y + 5), it["name"], font=F_SUB, fill=INK)
        bx = x + (w - iw) // 2; by = y + 20
        img.paste(tile_img(it["tid"], 7), (bx, by))
        d.rectangle([bx - 1, by - 1, bx + iw, by + iw], outline=TILE_BD)
        if it["sub"]:
            d.text((x + 8, by + iw + 2), it["sub"], font=F_ID, fill=IDCLR)
        return
    if it["kind"] == "mm":
        c = 8 * MM_SCALE
        d.rounded_rectangle([x, y, x + w, y + h], radius=6, fill=CARD, outline=CARD_BD)
        d.text((x + 10, y + 6), it["name"], font=F_NAME, fill=INK)
        by = y + 24
        d.rectangle([x + 10, by, x + 10 + c - 1, by + c - 1], fill=PAL[it["palidx"]], outline=TILE_BD)
        d.text((x + 10 + c + 2, by + c // 2 - 6), "→", font=F_NAME, fill=DIM)   # arrow
        tx = x + 10 + c + 12
        for t in it["tiles"]:
            img.paste(tile_img(t, MM_SCALE), (tx, by))
            d.rectangle([tx - 1, by - 1, tx + c, by + c], outline=TILE_BD)
            tx += c + 4
        if it["sub"]:
            d.text((x + 10, by + c + 3), it["sub"], font=F_ID, fill=IDCLR)
        return
    if it["kind"] == "marker":
        iw = 8 * 7
        d.rounded_rectangle([x, y, x + w, y + h], radius=5, fill=CARD, outline=CARD_BD)
        d.text((x + 8, y + 5), it["name"], font=F_SUB, fill=INK)
        bx = x + (w - iw) // 2; by = y + 20
        img.paste(glyph_img(it["words"], 7), (bx, by))
        d.rectangle([bx - 1, by - 1, bx + iw, by + iw], outline=TILE_BD)
        d.text((x + 8, by + iw + 2), "'%s'" % it["letter"], font=F_ID, fill=IDCLR)
        return
    if it["kind"] == "scene":
        h = len(it["cells"]); ww = max(len(r) for r in it["cells"])
        iw, ih = ww * 8 * SCENE_SCALE, h * 8 * SCENE_SCALE
        d.rounded_rectangle([x, y, x + w, y + measure(it)[1]], radius=6, fill=CARD, outline=CARD_BD)
        d.text((x + 10, y + 6), it["name"], font=F_NAME, fill=INK)
        bx = x + (w - iw) // 2; by = y + 24
        img.paste(scene_img(it["cells"], SCENE_SCALE), (bx, by))
        d.rectangle([bx - 1, by - 1, bx + iw, by + ih], outline=TILE_BD)
        if it["sub"]:
            d.text((x + 10, by + ih + 3), it["sub"], font=F_SUB, fill=DIM)
        return
    if it["kind"] == "strip":
        d.rounded_rectangle([x, y, x + w, y + h], radius=6, fill=CARD, outline=CARD_BD)
        d.text((x + 12, y + 6), it["label"], font=F_SH, fill=INK)
        if it["note"]:
            lw = tw(it["label"], F_SH)
            d.text((x + 12 + lw + 12, y + 7), it["note"], font=F_SUB, fill=DIM)
        ts = 8 * STRIP_SCALE
        cellw = ts + 6
        cols = it.get("cols")
        per = cols if cols else max(1, (w - 24) // cellw)
        gx, gy = x + 12, y + 26
        if cols:                              # frame-index header: f0 f1 f2 ...
            for c in range(per):
                lbl = "f%d" % c
                d.text((gx + c * cellw + (ts - tw(lbl, F_ID)) // 2, gy), lbl, font=F_ID, fill=ACCENT)
            gy += 15
        for i, tid in enumerate(range(it["start"], it["end"] + 1)):
            r, c = divmod(i, per)
            px = gx + c * cellw
            py = gy + r * (ts + 16)
            img.paste(tile_img(tid, STRIP_SCALE), (px, py))
            d.rectangle([px - 1, py - 1, px + ts, py + ts], outline=TILE_BD)
            ids = str(tid)
            d.text((px + (ts - tw(ids, F_ID)) // 2, py + ts + 2), ids, font=F_ID, fill=IDCLR)
        rl = it.get("row_labels")
        if rl and cols:                       # per-row cell label, to the right of the frames
            lx = gx + per * cellw + 10
            for r, txt in enumerate(rl):
                py = gy + r * (ts + 16)
                d.text((lx, py + (ts - 11) // 2), txt, font=F_SUB, fill=DIM)
        return
    if it["kind"] == "subhead":
        d.text((x + 2, y + 8), it["text"], font=F_SH, fill=ACCENT)
        d.line([(x + tw(it["text"], F_SH) + 12, y + 15), (x + w, y + 15)], fill=CARD_BD)
        return

# ---- build the zone-family composites --------------------------------------------
def res_zones():
    out = []
    for k in range(16):                      # (value + grade*4)*9 + RES_BUILD_BASE
        base = 261 + k * 9
        out.append(comp(str(base + 4), base, 3, 3, sub="%d-%d" % (base, base + 8)))
    return out

def com_zones():
    out = []
    for k in range(20):                      # (value + grade*5)*9 + COM_BUILD_BASE
        base = 432 + k * 9
        star = base <= 527 <= base + 8       # zone holding the Maxis easter-egg
        nm = "Maxis" if star else str(base + 4)
        out.append(comp(nm, base, 3, 3, sub="%d-%d" % (base, base + 8), star=star))
    return out

def ind_zones():
    out = []
    for k in range(8):                       # (value + grade*4)*9 + IND_BUILD_BASE
        base = 621 + k * 9
        out.append(comp(str(base + 4), base, 3, 3, sub="%d-%d" % (base, base + 8)))
    return out

def houses():
    return [tilecard("", t, sub=str(t)) for t in range(249, 261)]

# Open-drawbridge scenes, reconstructed from the do_bridge offset tables in src/data.c:
#   BRWH (horizontal road bridge) opens via vbridge_* -> leaves HBRDG0-3 (828-831)
#   BRWV (vertical   road bridge) opens via hbridge_* -> leaves VBRDG0-3 (948-951)
# Layout = the (dx,dy) offsets + match tiles; None cells fall back to river-blue.
_R = 2                                        # RIVER (water fill between the leaves)
HBRIDGE_SCENE = [                             # 5 wide x 2 tall, road runs east-west
    [829,  _R, _R, _R, 831],                  # raised left/right leaf tops (HBRDG1, HBRDG3)
    [828,  _R, 79, _R, 830],                  # leaf bottoms (HBRDG0, HBRDG2) + BRWH channel
]
VBRIDGE_SCENE = [                             # 2 wide x 5 tall, road runs north-south
    [948, 949],                               # top leaf    (VBRDG0, VBRDG1)
    [_R,  _R],
    [95,  _R],                                # BRWV channel
    [_R,  _R],
    [950, 951],                               # bottom leaf (VBRDG2, VBRDG3)
]

# ---- the document -----------------------------------------------------------------
SECTIONS = [
 ("Terrain & Nature", [
    strip("Bare land & water", 0, 20, "0 dirt · 2 river · 3 edge · 4 channel · 5-20 smoothed shoreline"),
    strip("Forest", 21, 36, "smoothed tree-edge variants (smooth_trees)"),
    strip("Park & grass", 37, 43, "37 park · 40-43 grass/fountain variants"),
 ]),
 ("Disasters & Transient", [
    strip("Rubble", 44, 47, cols=4), strip("Flood", 48, 51, cols=4),
    strip("Radioactive", 52, 55, cols=4),
    strip("Fire", 56, 63, cols=8, note="8-frame loop · spreads, then burns out to rubble"),
    strip("Small explosion (TINYEXP)", 860, 867, cols=8,
          note="8-frame one-shot (ends at 867) · map scan then turns it to rubble"),
    strip("Smoke puffs (SMOKEBASE)", 852, 859, cols=8, note="one 8-frame cycle"),
    tilecard("Power-out bolt", 827, sub="827 LIGHTNINGBOLT"),
 ]),
 ("Transport Networks", [
    strip("Roads, bridges, traffic & wired roads", 64, 206,
          "64-65 bridge · 66-79 road · 80-143 light traffic · 144-206 heavy traffic"),
    strip("Power lines", 208, 223, "H/V, corners, crossings, rail-over-power"),
    strip("Rail & rail-power", 224, 238),
    subhead("Drawbridges — open state (leaves raised for a passing ship; not animation frames)"),
    scene("Horizontal drawbridge", HBRIDGE_SCENE, sub="road E-W · leaves HBRDG0-3 828-831 · channel BRWH 79"),
    scene("Vertical drawbridge", VBRIDGE_SCENE, sub="road N-S · leaves VBRDG0-3 948-951 · channel BRWV 95"),
 ]),
 ("Residential zone", [
    subhead("Empty zone & single houses"),
    comp("Empty", 240, 3, 3, sub="240-248 (centre FREEZ 244)"),
    strip("Single houses — low density (HOUSE)", 249, 260),
    subhead("Developed — 16 buildings (4 density x 4 land-value)"),
 ] + res_zones()),
 ("Commercial zone", [
    subhead("Empty zone"),
    comp("Empty", 423, 3, 3, sub="423-431 (centre COMCLR 427)"),
    subhead("Developed — 20 buildings (5 density x 4 land-value)  ★ = Maxis easter-egg"),
 ] + com_zones()),
 ("Industrial zone", [
    subhead("Empty zone"),
    comp("Empty", 612, 3, 3, sub="612-620 (centre INDCLR 616)"),
    subhead("Developed — 8 buildings (4 density x 2 land-value)"),
 ] + ind_zones() + [
    subhead("Smoke-industry buildings & animated smokestacks"),
    strip("INDBASE2 static", 844, 851),
    strip("Smoke-industry buildings (SMOKE_IND_BASE)", 868, 883),
    strip("Animated smokestack cells (SMOKE_IND_ANIM = SMOKEBASE+32..+63)", 884, 915,
          cols=4, note="8 stack cells x 4-frame smoke (one cell per row)",
          row_labels=[  # from smoke_cell{1,2}_{anim,base}[8]: only ind zones v2,3,6,7 smoke
              "ind zone 643 · stack 1 @641", "ind zone 643 · stack 2 @644",
              "ind zone 652 · stack 1 @649", "ind zone 652 · stack 2 @650",
              "ind zone 679 · stack 1 @676", "ind zone 679 · stack 2 @677",
              "ind zone 688 · stack 1 @686", "ind zone 688 · stack 2 @689"]),
 ]),
 ("Civic services  —  3x3 buildings", [
    comp("Fire Station", 761, 3, 3, sub="761-769 (centre 765)"),
    comp("Police Station", 770, 3, 3, sub="770-778 (centre 774)"),
    comp("Church", 405, 3, 3, sub="405-413 (centre 409)"),
    comp("Hospital", 414, 3, 3, sub="414-422 (centre 418)"),
 ]),
 ("Power & major facilities", [
    comp("Coal Power Plant", 745, 4, 4, sub="745-760 (centre 750)"),
    comp("Nuclear Power Plant", 811, 4, 4, sub="811-826 (centre 816)"),
    comp("Sea Port", 693, 4, 4, sub="693-708 (centre 698)"),
    comp("Stadium", 779, 4, 4, sub="779-794 (centre 784)"),
    comp("Stadium — game on", 795, 4, 4, sub="795-810 (FULLSTADIUM 800)"),
    comp("Airport", 709, 6, 6, sub="709-744 (centre 716)"),
 ]),
 ("Animation cycles  —  one cell per row, columns = frames", [
    strip("Airport radar dish (RADAR)", 832, 839, cols=8, note="8-frame spin"),
    strip("Park fountain (FOUNTAIN)", 840, 843, cols=4),
    strip("Coal-plant smoke (COALSMOKE 1-4)", 916, 931, cols=4,
          note="4 stacks x 4 frames",  # powerplant_anim_dx/dy: 4 cells on the plant's right half
          row_labels=["coal stack 1 · plant cell (2,0)", "coal stack 2 · plant cell (3,0)",
                      "coal stack 3 · plant cell (2,1)", "coal stack 4 · plant cell (3,1)"]),
    strip("Football game — stadium overlay (FOOTBALLGAME)", 932, 947, cols=8,
          note="2 cells stacked vertically x 8 frames",
          row_labels=["field · upper half", "field · lower half"]),
    strip("Nuclear reactor swirl (NUCLEARSWIRL)", 952, 955, cols=4,
          note="plotted each tick at reactor+(0,1); query = 'Nuclear Power Plant'"),
    strip("Unused / blank", 956, 958, note="956-958 reserved blank tiles"),
 ]),
 ("Minimap tile colors  —  map overview (draw_minimap_base)", [
    subhead("Each tile id-range dithers to one game_palette colour; all built tiles collapse to grey"),
    mmcolor("Open land", 6, [0], "id 0 · palette 6 (0x431)"),
    mmcolor("Deep water / channel", 9, [4], "id 4 · palette 9 (0x227)"),
    mmcolor("River & shore", 1, [2, 10], "id 1-20 · palette 1 (0x005)"),
    mmcolor("Forest & park", 2, [28, 37], "id 21-39 · palette 2 (0x050)"),
    mmcolor("Grass (park variants)", 10, [42], "id 40-43 · palette 10 (0x272)"),
    mmcolor("Rubble / flood / fire", 8, [44, 50, 56], "id 44-63 · palette 8 (0x222) — disasters lose colour"),
    mmcolor("Built-up (all one grey)", 7, [66, 265, 436, 625], "id >=64 · palette 7 (0x555) — road/R/C/I not distinguished"),
    subhead("Sprite map markers (draw_sprite_map_markers) — white letter glyphs, one per active sprite"),
 ] + load_map_markers()),
]

# ---- flag-bit legend --------------------------------------------------------------
# The 16-bit tile word: low 10 bits = tile id, high 6 bits = flags (MSB..LSB, L->R).
FLAGS = [
    (0x8000, 15, "TILE_POWERED",     "getting power now"),
    (0x4000, 14, "TILE_CONDUCT",     "carries power"),
    (0x2000, 13, "TILE_BURNABLE",    "flammable"),
    (0x1000, 12, "TILE_BULLDOZABLE", "removable"),
    (0x0800, 11, "TILE_ANIM",        "animated cell"),
    (0x0400, 10, "TILE_ZONE",        "zone centre"),
]
LEGEND_H = 104

def draw_legend(d, x, y, w):
    title = "Tile word  ·  16-bit map cell"
    d.text((x + 2, y), title, font=F_SEC, fill=ACCENT)
    d.text((x + 2 + tw(title, F_SEC) + 24, y + 6),
           "low 10 bits = tile id (TILE_TYPEMASK 0x3FF)  ·  high 6 bits = flags",
           font=F_HSUB, fill=DIM)
    top = y + 34
    ch = 60
    gap = 8
    unit = (w - gap * 6) / 8.0          # 6 flag chips (1u) + id chip (2u)
    cx = x
    def chip(cw, hx, bit, name, meaning, idchip=False):
        d.rounded_rectangle([cx, top, cx + cw, top + ch], radius=6,
                            fill=BAND if idchip else CARD, outline=CARD_BD)
        d.text((cx + 10, top + 6), hx, font=F_SUB, fill=IDCLR)
        if bit:
            d.text((cx + cw - tw(bit, F_SUB) - 10, top + 6), bit, font=F_SUB, fill=DIM)
        d.text((cx + 10, top + 22), name, font=F_NAME, fill=ACCENT if idchip else INK)
        d.text((cx + 10, top + 42), meaning, font=F_SUB, fill=DIM)
    for hexv, bit, name, meaning in FLAGS:
        chip(unit, "0x%04X" % hexv, "bit %d" % bit, name, meaning)
        cx += unit + gap
    chip(unit * 2, "0x0000-0x03FF", "bits 9-0", "TILE_TYPEMASK  —  tile id 0-959", "", idchip=True)

# ---- lay out (flow) then paint ----------------------------------------------------
HEADER = 92
plan = []            # (item, x, y)
y = HEADER + LEGEND_H
for title, items in SECTIONS:
    plan.append(("__sec__", PAD, y, title)); y += 40
    cx, rowh = PAD, 0
    for it in items:
        w, h = measure(it)
        full = it["kind"] in ("strip", "subhead")
        if full or cx + w > WIDTH - PAD:
            if cx > PAD:                      # close current row
                y += rowh + GAP; rowh = 0
            cx = PAD
        plan.append((it, cx, y))
        if full:
            y += h + GAP
        else:
            cx += w + GAP; rowh = max(rowh, h)
    if rowh:
        y += rowh + GAP
    y += 16                                    # gap between sections
H = y + PAD

img = Image.new("RGB", (WIDTH, H), BG)
d = ImageDraw.Draw(img)
d.text((PAD, 26), "SimCity  ·  Atari ST", font=F_H1, fill=INK)
d.text((PAD, 62), "Grouped tile atlas  ·  961 map tiles decoded from g_tile_images @0x65CA6 "
                  "(8x8, 4-plane)  ·  multi-tile buildings re-assembled",
       font=F_HSUB, fill=DIM)
d.line([(PAD, HEADER - 12), (WIDTH - PAD, HEADER - 12)], fill=CARD_BD, width=2)
draw_legend(d, PAD, HEADER, WIDTH - 2 * PAD)

for entry in plan:
    if entry[0] == "__sec__":
        _, x, yy, title = entry
        d.rounded_rectangle([x, yy, WIDTH - PAD, yy + 30], radius=6, fill=BAND)
        d.text((x + 12, yy + 5), title, font=F_SEC, fill=ACCENT)
    else:
        it, x, yy = entry
        draw_item(d, it, x, yy)

img.save(OUT)
print("wrote %s  (%dx%d)" % (OUT, WIDTH, H))
