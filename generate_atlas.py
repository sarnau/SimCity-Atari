#!/usr/bin/env python3
"""
generate_atlas.py - Build a labeled PNG catalog of the extracted SimCity artwork.

Reads the PNGs produced by extract_artwork.py (artwork/images/ + artwork/sprites/)
and lays them out in a 4-column grid; each cell shows, in a row:  ID | name | image.

Usage: python3 generate_atlas.py [artwork_dir] [out.png]
"""
import os, re, sys, glob, json
from PIL import Image, ImageDraw, ImageFont

ART = sys.argv[1] if len(sys.argv) > 1 else "artwork"
OUT = sys.argv[2] if len(sys.argv) > 2 else "artwork/artwork_catalog.png"

# ---- collect entries (images first, then sprites in group/frame order) --------
def natkey(p):
    s = os.path.splitext(os.path.basename(p))[0]
    return [int(t) if t.isdigit() else t for t in re.split(r'(\d+)', s)]

# optional map: "<tree>_obj<NN>" -> semantic Ghidra label (tool_bulldozer_btn, ...)
NAMEMAP = json.load(open("name_map.json")) if os.path.exists("name_map.json") else {}
def semantic(stem):
    m = re.match(r'(.+_obj\d+)(?:_(\d+x\d+))?(_f\d+)?$', stem)
    if m:
        base = NAMEMAP.get(m.group(1))
        if base:
            return base + (m.group(3) or "")   # keep _f0/_f1 frame suffix
    return stem

entries = []   # (section, name, path)
for p in sorted(glob.glob(os.path.join(ART, "images", "*.png")), key=natkey):
    entries.append(("IMG", semantic(os.path.splitext(os.path.basename(p))[0]), p))
GROUP_ORDER = {g: i for i, g in enumerate(
    ["train", "helicopter", "airplane", "ship", "monster", "tornado", "explosion"])}
def sprkey(p):
    s = os.path.splitext(os.path.basename(p))[0]
    m = re.match(r'([a-z]+)_f(\d+)', s)
    return (GROUP_ORDER.get(m.group(1), 99), int(m.group(2))) if m else (99, s)
for p in sorted(glob.glob(os.path.join(ART, "sprites", "*.png")), key=sprkey):
    entries.append(("SPR", os.path.splitext(os.path.basename(p))[0], p))

n = len(entries)

# ---- layout constants ---------------------------------------------------------
COLS       = 4
CELL_W, CELL_H = 322, 96
GAP, MARGIN    = 14, 26
THUMB      = 76
HEADER     = 88
rows = (n + COLS - 1) // COLS
W = MARGIN * 2 + COLS * CELL_W + (COLS - 1) * GAP
H = HEADER + MARGIN + rows * (CELL_H + GAP) - GAP + MARGIN

# ---- palette (warm neutral, dark ink) -----------------------------------------
BG      = (244, 241, 234)
CELL_BG = (255, 255, 255)
CELL_BD = (222, 216, 203)
INK     = (34, 37, 43)
DIM     = (120, 126, 134)
ACCENT  = (183, 111, 20)
CHK_A, CHK_B = (210, 210, 214), (232, 232, 236)

def font(sz, bold=False):
    for path in ["/System/Library/Fonts/Menlo.ttc",
                 "/System/Library/Fonts/SFNSMono.ttf"]:
        if os.path.exists(path):
            try: return ImageFont.truetype(path, sz, index=(1 if bold and path.endswith("ttc") else 0))
            except Exception: pass
    return ImageFont.load_default()

F_ID   = font(13, bold=True)
F_NAME = font(14)
F_SUB  = font(11)
F_H1   = font(30, bold=True)
F_H2   = font(14)

img = Image.new("RGB", (W, H), BG)
d = ImageDraw.Draw(img)

# ---- header -------------------------------------------------------------------
d.text((MARGIN, 22), "SimCity Atari ST", font=F_H1, fill=INK)
nimg = sum(1 for e in entries if e[0] == "IMG")
nspr = n - nimg
d.text((MARGIN, 58), f"Artwork catalog  ·  {nimg} GEM images  ·  {nspr} sprite frames  ·  extracted from SIMCITY.PRG",
       font=F_H2, fill=DIM)
d.line([(MARGIN, HEADER - 8), (W - MARGIN, HEADER - 8)], fill=CELL_BD, width=2)

def checker(box, cell=8):
    w, h = box
    c = Image.new("RGB", (w, h), CHK_B)
    cd = ImageDraw.Draw(c)
    for y in range(0, h, cell):
        for x in range(0, w, cell):
            if (x // cell + y // cell) & 1:
                cd.rectangle([x, y, x + cell - 1, y + cell - 1], fill=CHK_A)
    return c

def fit(im, box):
    im = im.convert("RGBA")
    s = min(box / im.width, box / im.height)
    if s >= 1:  # upscale pixel art crisply, integer where possible
        s = max(1, int(s))
        return im.resize((im.width * s, im.height * s), Image.NEAREST)
    return im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS)

# ---- cells --------------------------------------------------------------------
for i, (sec, name, path) in enumerate(entries):
    r, c = divmod(i, COLS)
    x0 = MARGIN + c * (CELL_W + GAP)
    y0 = HEADER + MARGIN + r * (CELL_H + GAP)
    d.rounded_rectangle([x0, y0, x0 + CELL_W, y0 + CELL_H], radius=7,
                        fill=CELL_BG, outline=CELL_BD, width=1)
    # ID
    d.text((x0 + 12, y0 + 10), f"{i:02d}", font=F_ID, fill=ACCENT)
    d.text((x0 + 12, y0 + 28), sec, font=F_SUB, fill=DIM)
    # name (wrap to <=2 lines at ~18 chars)
    tx = x0 + 52
    parts, line = [], ""
    for w in re.split(r'(_)', name):
        if len(line) + len(w) > 20 and line:
            parts.append(line); line = w
        else:
            line += w
    parts.append(line)
    for k, ln in enumerate(parts[:3]):
        d.text((tx, y0 + 12 + k * 18), ln, font=F_NAME, fill=INK)
    # thumbnail on checkerboard, right-aligned
    box_x = x0 + CELL_W - THUMB - 12
    box_y = y0 + (CELL_H - THUMB) // 2
    bg = checker((THUMB, THUMB))
    th = fit(Image.open(path), THUMB)
    bg.paste(th, ((THUMB - th.width) // 2, (THUMB - th.height) // 2),
             th if th.mode == "RGBA" else None)
    d.rectangle([box_x - 1, box_y - 1, box_x + THUMB, box_y + THUMB], outline=CELL_BD)
    img.paste(bg, (box_x, box_y))

img.save(OUT)
print(f"wrote {OUT}  ({W}x{H}, {n} entries, {rows}x{COLS} grid)")
