#!/usr/bin/env python3
"""
generate_atlas.py - Grouped catalog of the extracted SimCity Atari ST artwork.

Reads the PNGs produced by extract_artwork.py (artwork/images/ + artwork/sprites/)
and lays them out by MEANING rather than as a flat grid, matching the visual
language of generate_tile_atlas.py (dark theme, labelled sections):

  * GEM images grouped by the RSC tree they live in (title / scenario screens,
    main-window tool palette, map-overview legend, graph window), each card
    tagged with its semantic Ghidra name from name_map.json.
  * Sprites grouped by entity (airplane, ship, train, monster, ...), each shown
    as a strip of all its rotation/animation frames with per-frame numbers.

Self-contained: needs only the artwork PNGs + name_map.json + Pillow.
Usage: python3 generate_atlas.py [artwork_dir] [out.png]
"""
import os, re, sys, glob, json
from PIL import Image, ImageDraw, ImageFont, ImageChops

ART = sys.argv[1] if len(sys.argv) > 1 else "artwork"
OUT = sys.argv[2] if len(sys.argv) > 2 else "artwork/artwork_catalog.png"
NAMEMAP = json.load(open("name_map.json")) if os.path.exists("name_map.json") else {}

def stem(p): return os.path.splitext(os.path.basename(p))[0]
def natkey(p):
    return [int(t) if t.isdigit() else t for t in re.split(r'(\d+)', stem(p))]

def semantic(s):
    m = re.match(r'(.+_obj\d+)(?:_\d+x\d+)?(_f\d+)?$', s)
    if m and NAMEMAP.get(m.group(1)):
        return NAMEMAP[m.group(1)] + (m.group(2) or "")
    return s

def objid(s):
    m = re.search(r'_(obj\d+)', s); return m.group(1) if m else ""
def dims(s):
    m = re.search(r'_(\d+x\d+)', s); return m.group(1) if m else ""

# ---- theme (matches generate_tile_atlas.py) ---------------------------------------
BG      = (24, 26, 32)
BAND    = (36, 40, 51)
CARD    = (32, 36, 45)
CARD_BD = (55, 61, 74)
THUMB_BD= (70, 77, 92)
INK     = (228, 231, 236)
DIM     = (144, 151, 162)
ACCENT  = (232, 170, 66)
IDCLR   = (110, 190, 205)
CHK_A, CHK_B = (46, 50, 60), (54, 59, 71)      # transparency checker (dark)

def font(sz, bold=False):
    for p in ("/System/Library/Fonts/Menlo.ttc", "/System/Library/Fonts/Monaco.ttf"):
        try: return ImageFont.truetype(p, sz, index=1 if bold else 0)
        except Exception: pass
    return ImageFont.load_default()
F_H1, F_HSUB = font(30, True), font(13)
F_SEC = font(19, True)
F_NAME, F_SUB, F_ID = font(13, True), font(11), font(9)
F_SH = font(12, True)

WIDTH, PAD, GAP = 1680, 34, 14
_mi = Image.new("RGB", (4, 4)); _md = ImageDraw.Draw(_mi)
def tw(s, f): b = _md.textbbox((0, 0), s, font=f); return b[2] - b[0]

def checker(w, h, cell=8):
    c = Image.new("RGB", (w, h), CHK_B); cd = ImageDraw.Draw(c)
    for y in range(0, h, cell):
        for x in range(0, w, cell):
            if (x // cell + y // cell) & 1:
                cd.rectangle([x, y, x + cell - 1, y + cell - 1], fill=CHK_A)
    return c

def autocrop(im):
    """Trim the uniform padding the extractor leaves around GEM objects (blank rows
    below the 320x256 screens, the black strip right of word-aligned button icons)."""
    rgb = im.convert("RGB")
    bg = rgb.getpixel((rgb.width - 1, rgb.height - 1))          # corner = padding colour
    bbox = ImageChops.difference(rgb, Image.new("RGB", rgb.size, bg)).getbbox()
    return im.crop(bbox) if bbox else im

def load_img(path):
    return autocrop(Image.open(path))                          # GEM images: clip to content

def fit(im, maxw, maxh):
    im = im.convert("RGBA")
    s = min(maxw / im.width, maxh / im.height)
    if s >= 1:                                   # crisp integer upscale for pixel art
        s = max(1, int(s))
        return im.resize((im.width * s, im.height * s), Image.NEAREST)
    return im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS)

def on_checker(im, box_w, box_h):
    bg = checker(box_w, box_h)
    ox, oy = (box_w - im.width) // 2, (box_h - im.height) // 2
    bg.paste(im, (ox, oy), im if im.mode == "RGBA" else None)
    return bg

# ---- item model -------------------------------------------------------------------
def imgcard(path, box=104):
    s = stem(path)
    return dict(kind="img", path=path, name=semantic(s), sub=(objid(s) + "  " + dims(s)).strip(), box=box)
def screencard(path, box_w=640, box_h=512):
    s = stem(path)
    return dict(kind="screen", path=path, name=semantic(s), sub=(objid(s) + "  " + dims(s)).strip(),
                bw=box_w, bh=box_h)
def spritestrip(name, paths, cell=84):
    return dict(kind="sprites", name=name, paths=paths, cell=cell)
def framecard(name, paths, box=120):
    # several frames of one object shown side by side in a single (non-splitting) card
    return dict(kind="frames", name=name, paths=paths, box=box)
def subhead(t): return dict(kind="subhead", text=t)

def measure(it):
    if it["kind"] == "img":
        b = it["box"]
        cw = max(b + 18, tw(it["name"], F_NAME) + 16, tw(it["sub"], F_ID) + 16, 130)
        ch = 20 + b + 16 + 10
        return cw, ch
    if it["kind"] == "screen":
        im = fit(load_img(it["path"]), it["bw"], it["bh"])
        cw = max(im.width + 20, tw(it["name"], F_NAME) + 20, 160)
        ch = 24 + im.height + 16 + 12
        return cw, ch
    if it["kind"] == "frames":
        ims = [fit(load_img(p), it["box"], it["box"]) for p in it["paths"]]
        iw = sum(i.width for i in ims) + 8 * (len(ims) - 1)
        ih = max(i.height for i in ims)
        cw = max(iw + 20, tw(it["name"], F_NAME) + 16, 130)
        return cw, 20 + ih + 16 + 10
    if it["kind"] == "sprites":
        n = len(it["paths"]); cell = it["cell"]
        per = max(1, (WIDTH - 2 * PAD - 24) // (cell + 8))
        rows = (n + per - 1) // per
        return WIDTH - 2 * PAD, 28 + rows * (cell + 16) + 10
    if it["kind"] == "subhead":
        return WIDTH - 2 * PAD, 26
    return 0, 0

def draw_item(d, it, x, y):
    w, h = measure(it)
    if it["kind"] == "img":
        b = it["box"]
        d.rounded_rectangle([x, y, x + w, y + h], radius=6, fill=CARD, outline=CARD_BD)
        d.text((x + 10, y + 6), it["name"][:26], font=F_NAME, fill=INK)
        im = fit(load_img(it["path"]), b, b)
        cell = on_checker(im, b, b)
        bx, by = x + (w - b) // 2, y + 22
        img.paste(cell, (bx, by))
        d.rectangle([bx - 1, by - 1, bx + b, by + b], outline=THUMB_BD)
        if it["sub"]:
            d.text((x + 10, by + b + 2), it["sub"], font=F_ID, fill=IDCLR)
        return
    if it["kind"] == "screen":
        im = fit(load_img(it["path"]), it["bw"], it["bh"])
        d.rounded_rectangle([x, y, x + w, y + h], radius=6, fill=CARD, outline=CARD_BD)
        d.text((x + 12, y + 6), it["name"], font=F_NAME, fill=INK)
        bx, by = x + (w - im.width) // 2, y + 24
        img.paste(on_checker(im, im.width, im.height), (bx, by))
        d.rectangle([bx - 1, by - 1, bx + im.width, by + im.height], outline=THUMB_BD)
        if it["sub"]:
            d.text((x + 12, by + im.height + 3), it["sub"], font=F_SUB, fill=DIM)
        return
    if it["kind"] == "frames":
        ims = [fit(load_img(p), it["box"], it["box"]) for p in it["paths"]]
        ih = max(i.height for i in ims); iw = sum(i.width for i in ims) + 8 * (len(ims) - 1)
        d.rounded_rectangle([x, y, x + w, y + measure(it)[1]], radius=6, fill=CARD, outline=CARD_BD)
        d.text((x + 10, y + 6), it["name"][:30], font=F_NAME, fill=INK)
        cx, by = x + (w - iw) // 2, y + 22
        for k, im in enumerate(ims):
            oy = by + (ih - im.height) // 2
            img.paste(on_checker(im, im.width, im.height), (cx, oy))
            d.rectangle([cx - 1, oy - 1, cx + im.width, oy + im.height], outline=THUMB_BD)
            m = re.search(r'_f(\d+)', stem(it["paths"][k])); lbl = "f%s" % (m.group(1) if m else "?")
            d.text((cx + (im.width - tw(lbl, F_ID)) // 2, by + ih + 2), lbl, font=F_ID, fill=IDCLR)
            cx += im.width + 8
        return
    if it["kind"] == "sprites":
        cell = it["cell"]; n = len(it["paths"])
        d.rounded_rectangle([x, y, x + w, y + measure(it)[1]], radius=6, fill=CARD, outline=CARD_BD)
        d.text((x + 12, y + 6), it["name"], font=F_SH, fill=INK)
        note = "%d frames" % n
        d.text((x + 12 + tw(it["name"], F_SH) + 12, y + 7), note, font=F_SUB, fill=DIM)
        per = max(1, (w - 24) // (cell + 8))
        gx, gy = x + 12, y + 26
        for i, p in enumerate(it["paths"]):
            r, c = divmod(i, per)
            px, py = gx + c * (cell + 8), gy + r * (cell + 16)
            im = fit(Image.open(p), cell, cell)
            img.paste(on_checker(im, cell, cell), (px, py))
            d.rectangle([px - 1, py - 1, px + cell, py + cell], outline=THUMB_BD)
            m = re.search(r'_f(\d+)', stem(p)); lbl = "f%s" % (m.group(1) if m else "?")
            d.text((px + (cell - tw(lbl, F_ID)) // 2, py + cell + 2), lbl, font=F_ID, fill=IDCLR)
        return
    if it["kind"] == "subhead":
        d.text((x + 2, y + 8), it["text"], font=F_SH, fill=ACCENT)
        d.line([(x + tw(it["text"], F_SH) + 12, y + 15), (x + w, y + 15)], fill=CARD_BD)

# ---- collect entries --------------------------------------------------------------
def imgs(ctx):
    return sorted(glob.glob(os.path.join(ART, "images", ctx + "_*.png")), key=natkey)

screens = [screencard(p) for p in (imgs("title") + imgs("scenario"))]

SPR_ORDER = ["airplane", "helicopter", "ship", "train", "monster", "tornado", "explosion"]
def spr(e):
    return sorted(glob.glob(os.path.join(ART, "sprites", e + "_f*.png")),
                  key=lambda p: int(re.search(r'_f(\d+)', stem(p)).group(1)))

SECTIONS = [
    ("Title & scenario screens", screens),
    ("Main window — tool palette & HUD", [imgcard(p) for p in imgs("main_window")]),
    ("Map overview — legend buttons", (lambda mo: (
        [imgcard(p) for p in mo if "_obj13_" not in p] +          # 9 single legend buttons
        [framecard("maplegend_scalebar", sorted(p for p in mo if "_obj13_" in p))]  # 2 frames together
    ))(imgs("map_overview"))),
    ("Graph window — buttons", [imgcard(p) for p in imgs("graph_window")]),
    ("Sprites — rotation / animation frames",
        [spritestrip(e, spr(e)) for e in SPR_ORDER if spr(e)]),
]

n_img = len(glob.glob(os.path.join(ART, "images", "*.png")))
n_spr = len(glob.glob(os.path.join(ART, "sprites", "*.png")))

# ---- flow layout, then paint ------------------------------------------------------
HEADER = 92
plan, y = [], HEADER
for title, items in SECTIONS:
    plan.append(("__sec__", PAD, y, title)); y += 40
    cx, rowh = PAD, 0
    for it in items:
        w, h = measure(it)
        full = it["kind"] in ("sprites", "subhead")
        if full or cx + w > WIDTH - PAD:
            if cx > PAD:
                y += rowh + GAP; rowh = 0
            cx = PAD
        plan.append((it, cx, y))
        if full:
            y += h + GAP
        else:
            cx += w + GAP; rowh = max(rowh, h)
    if rowh:
        y += rowh + GAP
    y += 16
H = y + PAD

img = Image.new("RGB", (WIDTH, H), BG)
d = ImageDraw.Draw(img)
d.text((PAD, 26), "SimCity  ·  Atari ST", font=F_H1, fill=INK)
d.text((PAD, 62), "Artwork catalog  ·  %d GEM images (RSC objects) + %d sprite frames  ·  "
                  "extracted from SIMCITY.PRG" % (n_img, n_spr), font=F_HSUB, fill=DIM)
d.line([(PAD, HEADER - 12), (WIDTH - PAD, HEADER - 12)], fill=CARD_BD, width=2)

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
