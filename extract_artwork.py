#!/usr/bin/env python3
"""
extract_artwork.py - Extract all image artwork from SimCity for the Atari ST
(SIMCITY.PRG) as PNG files.

Self-contained: needs only the SIMCITY.PRG binary and Pillow (pip install pillow).
All structure addresses are baked in - they are fixed for this build (Sozobon C,
GEMDOS PRG relocated to text base 0x30000; see CLAUDE.md / the Ghidra analysis).

Three kinds of artwork are extracted:
  images/  - GEM G_USERDEF objects: title & scenario backgrounds (320x256),
             tool-palette / preview / map-legend / graph-legend icons.
             ST word-interleaved 4-plane bitmaps (MFDB blit sources).
  sprites/ - moving objects: train, helicopter, airplane, ship, monster,
             tornado, explosion. Colour 0 is transparent (blit_offscreen self-mask).
  tiles/   - the 961 8x8x4 map tiles, both as a grid atlas and individually.

Usage:
    python3 extract_artwork.py [SIMCITY.PRG] [output_dir] [--scale N] [--tiles-individual]
Defaults: simcity/SIMCITY.PRG  ->  artwork/   scale 4x.
"""
import struct, os, sys
from PIL import Image

# ---------------------------------------------------------------- args
args = [a for a in sys.argv[1:] if not a.startswith("--")]
opts = [a for a in sys.argv[1:] if a.startswith("--")]
PRG_PATH = args[0] if len(args) > 0 else "simcity/SIMCITY.PRG"
OUT      = args[1] if len(args) > 1 else "artwork"
SCALE    = 4
if "--scale" in " ".join(opts):
    for a in opts:
        if a.startswith("--scale="): SCALE = int(a.split("=")[1])
TILES_INDIVIDUAL = "--tiles-individual" in opts

# ---------------------------------------------------------------- PRG address model
DATA = open(PRG_PATH, "rb").read()
magic, tsize, dsize = struct.unpack(">HII", DATA[:10])
assert magic == 0x601A, "not a GEMDOS PRG"
HDR, TEXTBASE = 28, 0x30000            # header, then TEXT at 0x30000, DATA follows
IMG_END_MEM = TEXTBASE + tsize + dsize # end of file-backed data (rest is BSS)

def fo(mem):  return HDR + (mem - TEXTBASE)          # memory addr -> file offset
def in_file(mem): return TEXTBASE <= mem < IMG_END_MEM
def rl(mem):  o = fo(mem); return struct.unpack(">I", DATA[o:o+4])[0]
def ru(mem):  o = fo(mem); return struct.unpack(">H", DATA[o:o+2])[0]
def rs(mem):  o = fo(mem); return struct.unpack(">h", DATA[o:o+2])[0]
def relo(v):  return v + TEXTBASE if v else 0        # unrelocated file ptr -> memory

# ---------------------------------------------------------------- palettes (ST 3-bit RGB)
def read_palette(mem, n=16):
    pal = []
    for i in range(n):
        w = ru(mem + i * 2)
        r, g, b = (w >> 8) & 7, (w >> 4) & 7, w & 7
        pal.append((r * 255 // 7, g * 255 // 7, b * 255 // 7))
    return pal

GAME_PAL     = read_palette(0x65c86)   # palette_65c86 - main game
TITLE_PAL    = read_palette(0x43b64)   # palette_43b64 - title screen
SCENARIO_PAL = read_palette(0x4dc04)   # scenario_select_palette

# fd_addr of the two full-screen backgrounds -> their dedicated palette
PAL_BY_FDADDR = {0x43b84: TITLE_PAL, 0x4dc24: SCENARIO_PAL}

# ---------------------------------------------------------------- pixel decoders
def decode_planar(mem, w, h, nplanes):
    """ST word-interleaved bitplanes (16px per plane-word). Used by USERDEF & sprites."""
    wpr = (w + 15) // 16
    rowbytes = wpr * nplanes * 2
    px = []
    for y in range(h):
        row = []
        base = fo(mem) + y * rowbytes
        for wg in range(wpr):
            g = base + wg * nplanes * 2
            planes = [struct.unpack(">H", DATA[g+p*2:g+p*2+2])[0] for p in range(nplanes)]
            for bit in range(16):
                x = wg * 16 + bit
                if x >= w: break
                c = 0
                for p in range(nplanes):
                    if (planes[p] >> (15 - bit)) & 1: c |= (1 << p)
                row.append(c)
        px.append(row)
    return px

def decode_tile(mem):
    """Map tile: 8x8, 4 planes packed as 4 plane-BYTES per row (32 bytes total)."""
    px = []
    for y in range(8):
        o = fo(mem) + y * 4
        p0, p1, p2, p3 = DATA[o], DATA[o+1], DATA[o+2], DATA[o+3]
        row = []
        for x in range(8):
            b = 7 - x
            row.append(((p0>>b)&1) | (((p1>>b)&1)<<1) | (((p2>>b)&1)<<2) | (((p3>>b)&1)<<3))
        px.append(row)
    return px

def to_image(px, pal, transparent0=False, scale=1):
    h = len(px); w = len(px[0]) if h else 0
    img = Image.new("RGBA", (w, h))
    put = img.load()
    for y in range(h):
        for x in range(w):
            c = px[y][x]
            if transparent0 and c == 0:
                put[x, y] = (0, 0, 0, 0)
            else:
                put[x, y] = (*(pal[c] if c < len(pal) else (255, 0, 255)), 255)
    if scale > 1:
        img = img.resize((w * scale, h * scale), Image.NEAREST)
    return img

def mkdir(*p):
    d = os.path.join(OUT, *p); os.makedirs(d, exist_ok=True); return d

# ---------------------------------------------------------------- 1) GEM USERDEF images
# The 6 static OBJECT trees in DATA; each G_USERDEF (ob_type 24) ob_spec ->
# IMAGE_USERBLK{draw_func, IMAGE_DRAW_PARAM*} -> MFDB{fd_addr, w, h, .., nplanes}.
TREES = [
    ("title",        0x4dba4, 4),
    ("scenario",     0x57c44, 9),
    ("newdesk",      0x57de8, 1),
    ("main_window",  0x5cba8, 22),
    ("map_overview", 0x5ee26, 14),
    ("graph_window", 0x5fa1a, 12),
]

def resolve_frames(param):
    """Return [(pixels_mem, w, h, nplanes), ...] for a USERDEF's IMAGE_DRAW_PARAM.
    Normally param.mfdb.fd_addr points straight at the pixels (one frame). A few
    objects (the map-legend scale bar) instead point fd_addr at a *list of MFDBs*,
    each of which points at one frame's pixels - follow that extra indirection."""
    fd = relo(rl(param)); w = ru(param + 4); h = ru(param + 6); np = ru(param + 12)
    if not (fd and in_file(fd)):
        return []
    inner = relo(rl(fd))
    # indirect: fd points to consecutive 20-byte MFDBs whose w/h match this param
    if in_file(inner) and ru(fd + 4) == w and ru(fd + 6) == h:
        frames, k = [], 0
        while True:
            m = fd + k * 20
            ip = relo(rl(m))
            if not (in_file(m) and in_file(ip) and ru(m + 4) == w and ru(m + 6) == h):
                break
            if ip >= fd:                 # back-reference into the descriptor block -> stop
                break
            frames.append((ip, w, h, np)); k += 1
        if frames:
            return frames
    return [(fd, w, h, np)]              # direct: pixels at fd_addr

def extract_userdefs():
    d = mkdir("images"); n = 0
    for tname, base, cnt in TREES:
        for i in range(cnt):
            o = base + i * 24
            if (ru(o + 6) & 0xff) != 24:            # G_USERDEF only
                continue
            ub = relo(rl(o + 12))
            if not ub:
                continue
            frames = resolve_frames(relo(rl(ub + 4)))
            if not frames:                          # BSS runtime render buffer -> skip
                continue
            for k, (pixels, w, h, nplanes) in enumerate(frames):
                pal = PAL_BY_FDADDR.get(pixels, GAME_PAL)
                px = decode_planar(pixels, w, h, nplanes)
                sc = 1 if max(w, h) > 96 else SCALE
                suffix = "" if len(frames) == 1 else f"_f{k}"
                to_image(px, pal, scale=sc).save(
                    os.path.join(d, f"{tname}_obj{i:02d}_{w}x{h}{suffix}.png"))
                n += 1
    print(f"  images/  : {n} USERDEF images")

# ---------------------------------------------------------------- 2) sprites
SPRITE_TABLE = 0x65c62                                # g_sprite_table[9]  (void*[])
SPRITE_LO, SPRITE_HI = 0x5fdc2, 0x65c62
SPRITE_NAMES = {1: "train", 2: "helicopter", 3: "airplane", 4: "ship",
                5: "monster", 6: "tornado", 7: "explosion"}

def extract_sprites():
    d = mkdir("sprites"); n = 0
    for t, name in SPRITE_NAMES.items():
        grp = relo(rl(SPRITE_TABLE + t * 4))
        if not (SPRITE_LO <= grp < SPRITE_HI):
            continue
        j = 1
        while True:                                  # frame ptrs at [1..]; [0] is a header
            fp = relo(rl(grp + j * 4))
            if not (SPRITE_LO <= fp < SPRITE_HI):
                break
            w, h = rs(fp), rs(fp + 2)
            if not (0 < w <= 64 and 0 < h <= 64):
                break
            # frame descriptor = {short w; short h; void *pixels}; pixels live in a
            # SEPARATE block (immediately before the descriptor). blit_offscreen reads
            # src_desc[0]=w, src_desc[1]=h, *(src_desc+4)=pixel ptr; colour 0 = transparent.
            pixels = relo(rl(fp + 4))
            px = decode_planar(pixels, w, h, 4)
            to_image(px, GAME_PAL, transparent0=True, scale=SCALE).save(
                os.path.join(d, f"{name}_f{j}.png"))
            n += 1; j += 1
    print(f"  sprites/ : {n} sprite frames")

# ---------------------------------------------------------------- 3) map tiles
TILE_BASE, TILE_COUNT = 0x65ca6, 961                 # g_tile_images, TILE_IMG[961]

def extract_tiles():
    cols = 32
    rows = (TILE_COUNT + cols - 1) // cols
    cell = 8 * SCALE
    atlas = Image.new("RGBA", (cols * cell, rows * cell), (30, 30, 30, 255))
    dind = mkdir("tiles") if TILES_INDIVIDUAL else None
    for t in range(TILE_COUNT):
        img = to_image(decode_tile(TILE_BASE + t * 32), GAME_PAL, scale=SCALE)
        atlas.paste(img, ((t % cols) * cell, (t // cols) * cell))
        if TILES_INDIVIDUAL:
            img.save(os.path.join(dind, f"tile_{t:03d}.png"))
    atlas.save(os.path.join(OUT, "tiles_atlas.png"))
    extra = " + tiles/ individual" if TILES_INDIVIDUAL else ""
    print(f"  tiles_atlas.png : {TILE_COUNT} tiles ({cols}x{rows} grid){extra}")

# ---------------------------------------------------------------- palette swatches (bonus)
def extract_palettes():
    for name, pal in [("game", GAME_PAL), ("title", TITLE_PAL), ("scenario", SCENARIO_PAL)]:
        img = Image.new("RGB", (16 * 16, 16))
        for i, c in enumerate(pal):
            for x in range(16):
                for y in range(16):
                    img.putpixel((i * 16 + x, y), c)
        img.save(os.path.join(OUT, f"palette_{name}.png"))

# ---------------------------------------------------------------- main
if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    print(f"SIMCITY.PRG artwork -> {OUT}/  (scale {SCALE}x)")
    extract_userdefs()
    extract_sprites()
    extract_tiles()
    extract_palettes()
    print("done.")
