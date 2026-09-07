#!/usr/bin/env python3
"""gen_architecture.py - generate docs/ARCHITECTURE.md, the top-level subsystem map.

Combines a *curated* layer/module map (below) with data computed live from the source
tree + recon/ghidra_export.json:
  * each reconstructed module's address range and function count (by scanning which
    functions each src/*.c and src/asm/*.s file defines);
  * the library layer (dLibs / GEMFAST / FFP) bucketed from the functions that are
    NOT in any clean module.

Refresh:  python3 recon/export_ghidra.py && python3 recon/gen_architecture.py
"""
import os, re, sys, json, glob

HERE = os.path.dirname(__file__)
ROOT = os.path.normpath(os.path.join(HERE, ".."))
EXPORT = os.path.join(HERE, "ghidra_export.json")
OUT = os.path.join(ROOT, "docs", "ARCHITECTURE.md")

# ---- curated subsystem map: layer -> [(module file, one-line description)] -----------
# Descriptions distilled from recon/README.md.  Files not listed here (crt0/dLibs/GEMFAST/
# FFP) are the library layer, summarised separately from the unmapped functions.
LAYERS = [
 ("Boot & scheduling", "Process entry, GEM init, and the cooperative VBL kernel everything runs on.", [
    ("boot.c",        "main, gem_init, app_shutdown, start_new_city, run_title_screen + the main loop"),
    ("scheduler.c",   "cooperative VBL green-thread kernel: task create/park/yield/resume + the VBL tick"),
 ]),
 ("Simulation core", "The Micropolis engine: the per-tick map sweep and everything it drives — including the "
   "power flood fill, which is `do_power_scan` in `src/asm/power.s`, not per-tile propagation.", [
    ("mapscan.c",     "per-tile dispatcher (map_scan) + road/rail handlers + pop-density/pollution/land-value scans"),
    ("zones.c",       "residential/commercial/industrial zone handlers + population helpers"),
    ("zone_build.c",  "zone grow/decline building placement + industrial smoke animation"),
    ("special_zones.c","seaport/airport/power/fire/police/stadium/nuclear per-tick + fire damage + church/hospital"),
    ("build.c",       "do_tool: the central place-a-tile handler over the tool descriptors + bulldoze/rubble"),
    ("bridge.c",      "drawbridge raise/lower animation as ships pass"),
    ("terraform.c",   "random map generator: rivers/lakes/trees brushes + river/tree edge smoothing"),
    ("disasters.c",   "earthquake, fire, flood, radioactive, monster/tornado/air-crash, nuclear meltdown"),
    ("traffic.c",     "traffic density generation + road/rail path search + tile predicates"),
    ("overlays.c",    "crime scan + the police/pollution/fire/generic coverage box-smoothers"),
    ("rci.c",         "the RCI demand engine (sim_frame), FFP-float valve math"),
    ("eval.c",        "per-zone demand scoring"),
    ("evaluation.c",  "census (calc_city_pop / city class), unemployment, scenario win/lose checks"),
    ("finance.c",     "yearly taxation + budget funding allocation"),
    ("problems.c",    "the SendMessages advisory dispatcher + the city score/rating"),
    ("history.c",     "census-history scroll (10yr/120yr) + trend-graph rescale"),
    ("sim_init.c",    "reset_sim_state / sim_init_newcity / sim_init_loadcity"),
    ("protection.c",  "manual-lookup copy protection + the answer-table keystream cipher"),
 ]),
 ("GEM application & UI", "SimCity's own window/dialog/menu code, over the GEMFAST AES/VDI wrappers.", [
    ("frontend.c",    "the title screen and the scenario picker"),
    ("window.c",      "window lifecycle over the 4-slot g_window_table"),
    ("window_events.c","AES message dispatch, zoom toggle, title bar, background window-refresh task"),
    ("edit_window.c", "the main editor window loop: keyboard/tool handling + tool drag placement"),
    ("map_window.c",  "minimap window loop + click-to-scroll + setup_map_legends (minimap renderer selection)"),
    ("map_view.c",    "editor map-view pan/centre, scroll-bar + affordable-tool sync, overlay->query mapping"),
    ("graphs.c",      "graphs window loop, the RCI demand bar graph, and the history-trend plotter"),
    ("dialog.c",      "modal RSC-form runners + object/key handlers"),
    ("menu.c",        "menu dispatch, enable/disable, keyboard shortcuts + the MONEY cheat"),
    ("city_dialogs.c","new-city, zone-query and yearly-evaluation dialogs"),
    ("budget_dialog.c","the budget dialog population (RSC tree 14)"),
    ("notice.c",      "the pending-notice flasher + scrolling-ticker loader"),
    ("messages.c",    "message setters, show_notice, and send_messages (ticker + priority notice queue)"),
    ("objtree.c",     "OBJECT-tree helpers (obj_set_state/select/draw/...)"),
    ("format.c",      "number / dollar-amount formatting"),
    ("fileutil.c",    "the GEM file selector and the path plumbing around it"),
    ("viewbox.c",     "the minimap view box, the editor cursor box and the graph frame"),
 ]),
 ("Rendering", "8x8 four-plane tiles (32 bytes each, one longword per row) and sprites composited into "
   "`g_map_offscreen` — 256x152, nineteen tile rows — then blitted to the GEM screen by a USERDEF callback. "
   "The minimap is the same machinery at three scales into one 128x108 bitmap: one pixel per tile, 2x2 per "
   "60x50 overlay cell, one 8x8 glyph per 15x13 coverage cell.", [
    ("spritedraw.c",  "draw_sprite, and the artwork behind it: the 961 tile images, the 35 minimap/digit glyphs, the sprite frame tables"),
    ("toolart.c",     "the editor window's artwork and its OBJECT tree"),
 ]),
 ("Persistence & data", "The city-file format and the initialized DATA/BSS segment. `data.c` used to be one catch-all; it is seven files now, because each is a separate OBJECT in the shipped binary and the linker interleaves them with the code modules — the addresses in the descriptions are where each one's DATA begins.", [
    ("cityfile.c",    ".CTY/.PSN save/load: the flat 0x6a70-byte scatter/gather + file selector + scenario load"),
    ("crt0data.c",    "dLibs runtime data: crt0's panic strings and the variables it keeps (DATA+0x00000)"),
    ("blitmask.c",    "blit_bitmap's edge masks and the stack size crt0 reads (DATA+0x1427e)"),
    ("tileanim.c",    "the tile-animation successor table read by animate_tiles (DATA+0x159fa)"),
    ("minimask.c",    "the minimap overlay dither masks and the coverage glyphs (DATA+0x1b534)"),
    ("linecol.c",     "draw_line's per-colour plane patterns (DATA+0x1c0c2)"),
    ("data_art.c",    "artwork/RSC struct globals (IMAGE_*, OBJECT trees, MFDBs) — from recon/gen_data_art.py"),
    ("data_bss.c",    "what is left of the BSS catch-all: the commons no single module owns, plus the notes on the 0x7300c .bss/commons split — most globals now live in the module that owns them, because that is what fixes their address"),
 ]),
 ("Audio", "The sound effects layer over the YM2149 driver.", [
    ("sound.c",       "the play_sfx / play_sound / sound_stop wrappers (Super-mode bracketed)"),
 ]),
 ("Hand-written 68000 assembly", "Assembly in the original, and byte-exact here: every routine is diffed against the shipped machine code by `make verify-asm`. Some of it is what C cannot express (the context switch, Line-A, the trap dispatchers); the rest is library code whose in-tree build differs from the one SimCity was linked against, so it is transcribed rather than dropped in.", [
    ("asm/connect.s", "the whole connect_tile build/bulldoze/funds subsystem (incl. neutralize_road)"),
    ("asm/render.s",  "the raster primitives: blit_bitmap/_offscreen, draw_map_tile, draw_line, draw_minimap_*, animate_tiles"),
    ("asm/gfxio.s",   "the graph-bitmap primitives, the LZSS codec and the buffered file reader"),
    ("asm/sound.s",   "the David Whittaker YM2149 3-voice sound driver"),
    ("asm/power.s",   "the power-grid flood fill, and the power stack it walks"),
    ("asm/sched.s",   "the cooperative context switch: task_yield / task_resume — the SP swap C cannot express"),
    ("asm/rng.s",     "the three additive RNGs (sprite_rand / mapgen_rand / sim_rand) sharing rand_core"),
    ("asm/geom.s",    "the rect block: rc_intersect, rect_equal and in_map_bounds around a shared tail"),
    ("asm/mem.s",     "memsetw, the word-wide block fill"),
    ("asm/mouse.s",   "show_mouse / hide_mouse (Line-A)"),
    ("asm/libc.s",    "the dLibs runtime the original linked: crt0, the four trap dispatchers, string/mem"),
    ("asm/libgem.s",  "the GEM bindings that are in no archive in the tree (the file selector's)"),
    ("asm/ffp.s",     "LIBM's fpconv.o — the tree's build of that member differs from the shipped one"),
 ]),
]

# sprites.c straddles sim + render; list it under the simulation core.
LAYERS[1][2].insert(6, ("sprites.c", "sprite direction/spawn/movement (ship/train/plane/heli/monster/tornado) + collision + map markers"))

# ---- library layer buckets (the functions NOT in any clean module) -------------------
LIB_BUCKETS = [
 ("dLibs / Sozobon runtime", r"^(_start|gemdos|bios|xbios|bdos|chkstk|str|mem|_?ov|i?_?l(div|mul|mod|neg|sr|sl)|"
                             r"u?ldiv|lrem|sprintf|printf|puts|putchar|atol|abs|toupper|tolower|rand$|srand$|Cconws|Super)", ),
 ("Sozobon FFP float library", r"^fp_"),
 ("GEMFAST AES / VDI bindings", r"^(aes_|vdi_|appl_|evnt_|menu_|objc_|form_|fsel_|graf_|wind_|rsrc_|shel_|scrp_|"
                                r"v_|vs_|vr_|vq_|vst_|vsl_|vsf_|vsm_|vro_|vrt_|vex_|vqt_)"),
]

# ---- the link map: what LD actually laid down, and where -------------------------------
# `make link` runs LD with -m, so its console log carries the load map: one line per object,
# "NAME<TAB>T <size> @<addr>" with a D and/or B section following.  That is the object layout
# straight from the linker rather than inferred, so the table is generated from it when a build
# is present.  Addresses in the log are load-base-0; TEXT starts at 0x30000.
# recon/link_map.txt is LD's load map, written by tools/stemu/link.sh with the full object
# names (LD's own map truncates them to eight characters, which loses the .LO/.JO/.LB suffix
# that says what kind of object it is).  The table below is generated from THIS file and not
# from build/, so the document regenerates identically on a clean checkout - `make docs` after
# a fresh clone produces no diff.  Relink to change it.
LINKMAP = os.path.join(HERE, "link_map.txt")
LINKSH  = os.path.join(ROOT, "tools", "stemu", "link.sh")

def _merges():
    """{unit: [modules]} for the packed units, read from link.sh's MERGE default."""
    if not os.path.exists(LINKSH):
        return {}
    m = re.search(r'^MERGE="\$\{MERGE-(.*?)\}"', open(LINKSH, errors="replace").read(), re.M | re.S)
    if not m:
        return {}
    out = {}
    for grp in m.group(1).replace("\\\n", "").split(";"):
        parts = [x.strip() for x in grp.split(",") if x.strip()]
        if len(parts) > 1:
            out[parts[0]] = parts
    return out

def link_map():
    """[(object, {section: (size, address)})] in link order, or [] if there is no build."""
    if not os.path.exists(LINKMAP):
        sys.stderr.write("  no %s: the object table is omitted - run tools/stemu/link.sh\n"
                         % os.path.relpath(LINKMAP, ROOT))
        return []
    txt = open(LINKMAP, errors="replace").read().replace("\r", "")
    out = []
    for m in re.finditer(r'^([A-Z0-9_.]+)\t((?:[TDB] [0-9a-f]+ @[0-9a-f]+\t?)+)\s*$', txt, re.M):
        secs = {k: (int(sz, 16), int(a, 16) + 0x30000)
                for k, sz, a in re.findall(r'([TDB]) ([0-9a-f]+) @([0-9a-f]+)', m.group(2))}
        out.append((m.group(1), secs))
    return out

def load():
    fs = json.load(open(EXPORT))["functions"]
    return {f["name"]: int(f["addr"], 16) for f in fs}

def module_of(names, unmatched=None):
    """func name -> src file that defines it (K&R defs in .c; `---- name @` headers in .s).

    Matching is BY NAME, so a function the reconstruction had to rename does not match and its
    module does not get credit for it.  That is not hypothetical: Sozobon truncates symbols to
    eight characters including the underscore, and de-colliding them produced names like
    `dialo_key_han` and `messa_once_sen` that the Ghidra export has never heard of.  `unmatched`
    collects them so the count below can say how many the tables are missing rather than
    quietly under-reporting."""
    m = {}
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "*.c"))):
        base = os.path.basename(p)
        for i, l in enumerate(open(p).read().split("\n")):
            mm = re.match(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\(', l)
            if mm and not l.rstrip().endswith(";"):
                if mm.group(1) in names:
                    m.setdefault(mm.group(1), base)
                elif unmatched is not None:
                    unmatched.append((base, mm.group(1)))
    for p in glob.glob(os.path.join(ROOT, "src", "asm", "*.s")):
        base = "asm/" + os.path.basename(p)
        for mm in re.finditer(r'----\s*(\w+)\s*@', open(p).read()):
            if mm.group(1) in names:
                m.setdefault(mm.group(1), base)
    return m

def main():
    names = load()
    unmatched = []
    mod = module_of(names, unmatched)            # func -> file
    by_file = {}
    for fn, f in mod.items():
        by_file.setdefault(f, []).append(names[fn])
    def rng(f):
        a = by_file.get(f, [])
        return ("0x%05x–0x%05x" % (min(a), max(a))) if a else "—", len(a)

    listed = {f for _, _, mods in LAYERS for f, _ in mods}
    mapped_funcs = {fn for fn, f in mod.items() if f in listed}
    lib_funcs = sorted(set(names) - mapped_funcs, key=lambda n: names[n])

    out = ["# Architecture", ""]
    out.append("How the SimCity/Atari ST binary is organised — the layers, the reconstructed "
               "modules that make up each one, and where they live in memory. Auto-generated by "
               "`recon/gen_architecture.py`; per-module address ranges and counts are computed from "
               "the source tree + `recon/ghidra_export.json`. For the full per-function list see "
               "[FUNCTIONS.md](FUNCTIONS.md); to build/verify see [VERIFICATION.md](VERIFICATION.md).")
    out.append("")
    out.append("The code is layered bottom-up: a compiler/OS runtime and GEM binding library at the "
               "base, then SimCity's own GEM application, the Micropolis simulation engine, and the "
               "rendering pipeline on top. `%d` functions total — `%d` in the reconstructed modules "
               "below, `%d` in the library layer." % (len(names), len(mapped_funcs), len(lib_funcs)))
    if unmatched:
        out.append("")
        out.append("> The per-module counts are matched **by name**, and %d function%s in the source "
                   "carr%s a name the Ghidra export does not have — the renames that keep symbols "
                   "distinct once Sozobon truncates them to eight characters (`dialo_key_han`, "
                   "`messa_once_sen`, `updat4_title`, …). Those modules are credited with fewer "
                   "functions here than they define; the binary is unaffected, the two name sets have "
                   "simply drifted." % (len(unmatched), "" if len(unmatched) == 1 else "s",
                                        "ies" if len(unmatched) == 1 else "y"))
    out.append("")

    out.append("## Memory map")
    out.append("")
    out.append("GEMDOS `.PRG` loaded at TEXT base `0x30000` (relocated by the loader script):")
    out.append("")
    out.append("| Block | Range | Contents |")
    out.append("|-------|-------|----------|")
    for b in [("`basepage`", "0x2FF00–0x30000", "128-byte GEMDOS basepage"),
              ("`TEXT` (RX)", "0x30000–0x43B26", "code — entry `_start` @0x30000, `main` @0x3272C"),
              ("`DATA` (RW)", "0x43B26–0x6D926", "initialized data (tables, tile images, RSC objects)"),
              ("`BSS` (RW)", "0x6D926–0x8A038", "zero-init (~116 KB; all-static memory, no malloc)"),
              ("`LOWMEM`", "0x0–0x7FF", "Atari ST system variables"),
              ("`IO`", "0xFF0000–0xFFFFFF", "hardware registers (video, YM2149, MFP, ACIA)")]:
        out.append("| %s | `%s` | %s |" % b)
    out.append("")

    out.append("## Object layout")
    out.append("")
    out.append("The modules below are not just an organising idea — they are the binary's own "
               "objects, and the order they are linked in is recoverable from it. Each object owns "
               "one contiguous run of TEXT, so the runs partition the segment; the same objects "
               "interleave in DATA, and in BSS they land in two halves, every object's `.bss` "
               "section first in link order and then the commons, split at `0x7300c` (the end of "
               "`aescomn.o`'s AES block). Reproducing that ordering is what makes the rebuild "
               "byte-identical rather than merely correct — see "
               "[BYTE-IDENTICAL-LINK.md](BYTE-IDENTICAL-LINK.md). It is also why a global lives in "
               "the module it does: a `static` goes into that object's `.bss`, a file-scope "
               "definition becomes a common, and the two halves are far apart.")
    out.append("")
    lm = link_map()
    if lm:
        out.append("### The objects, in link order")
        out.append("")
        out.append("Straight from LD's own `-m` load map, so this is what the linker laid down "
                   "rather than what anything inferred. `.LO` is a merged unit — LD's file table "
                   "is sixty entries and the archive members would not otherwise fit, so modules "
                   "that do not call each other are packed together (a call *between* two modules "
                   "in one unit becomes a 4-byte `bsr` where the original has a 6-byte absolute "
                   "`jsr`, which is why the pairs come from the call graph). `.JO` is an assembled "
                   "hand-asm object, `.LB` an archive member extracted so it can be placed at its "
                   "own address, and a plain `.O` a single C module.")
        out.append("")
        merged = _merges()
        out.append("| # | Object | packs | TEXT | DATA | BSS |")
        out.append("|--:|--------|-------|------|------|-----|")
        for i, (nm, sec) in enumerate(lm, 1):
            def cell(k):
                if k not in sec:
                    return "—"
                sz, a = sec[k]
                return "`0x%05x` +%d" % (a, sz)
            name = nm
            stem = os.path.splitext(name)[0]
            packs = " + ".join(merged.get(stem, [])) if stem in merged else ""
            out.append("| %d | `%s` | %s | %s | %s | %s |"
                       % (i, name, packs, cell("T"), cell("D"), cell("B")))
        out.append("")
        # (address, size), sorted by ADDRESS - the map stores them the other way round
        spans = sorted((a, sz) for _, sec in lm if "T" in sec for sz, a in [sec["T"]])
        contiguous = all(spans[i][0] + spans[i][1] == spans[i + 1][0] for i in range(len(spans) - 1))
        out.append("Those TEXT spans **tile the segment**: %d of them, `0x%05x` to `0x%05x`, "
                   "%d bytes, %s. That is the rule the whole layout rests on — an object owns one "
                   "contiguous run of TEXT — checked against the linker's own map rather than "
                   "assumed."
                   % (len(spans), spans[0][0], spans[-1][0] + spans[-1][1],
                      sum(sz for _, sz in spans),
                      "no gap and no overlap" if contiguous else "**with a discontinuity**"))
        out.append("")
        out.append("LDFILE lists **60 files — exactly LD's file-table cap** — so nothing can be added "
                   "to the link without merging something first. Two of them have no line here "
                   "because LD gave them no section. `DATA_BSS.O` (294 bytes: a header and 266 "
                   "symbols) is nothing but commons, which LD allocates after every `.bss` section — "
                   "the split described above. `ASM99.JO` is **28 bytes, a bare DRI header with no "
                   "text, data, bss or symbols at all**: it is the catch-all the asm translator sends "
                   "anything unplaced to, and it is empty because its two routines (`aes_call`, "
                   "`aes_call2`) are skipped in favour of the archive member that supplies them. The "
                   "slot is kept so a future stray routine has somewhere to land.")
        out.append("")
    out.append("## Subsystems")
    out.append("")
    for name, desc, mods in LAYERS:
        out.append("### " + name)
        out.append("")
        out.append(desc)
        out.append("")
        out.append("| Module | Address range | Fns | Role |")
        out.append("|--------|---------------|----:|------|")
        for f, role in mods:
            r, n = rng(f)
            out.append("| `src/%s` | `%s` | %d | %s |" % (f, r, n, role))
        out.append("")

    out.append("### Library layer")
    out.append("")
    out.append("Library code the game links rather than contains: the functions not owned by any module "
               "above. Most of it is dropped in from the archives in `tools/`, which hold the very builds "
               "SimCity was linked against - 24 of the 25 members the link pulls are byte-identical in the "
               "shipped binary. The exceptions are transcribed by hand into `src/asm` and verified there: "
               "dLibs' crt0 and string/memory routines, the file selector's GEM bindings, and LIBM's "
               "`fpconv.o`, all three because the copy in the tree is a different build from the one the "
               "game shipped with.")
    out.append("")
    out.append("| Library | Fns | Notes |")
    out.append("|---------|----:|-------|")
    accounted = set()
    for lib, pat in LIB_BUCKETS:
        rx = re.compile(pat)
        hit = [n for n in lib_funcs if rx.match(n) and n not in accounted]
        accounted.update(hit)
        if hit:
            lo, hi = min(names[n] for n in hit), max(names[n] for n in hit)
            out.append("| **%s** | %d | `0x%05x–0x%05x` |" % (lib, len(hit), lo, hi))
    rest = [n for n in lib_funcs if n not in accounted]
    if rest:
        lo, hi = min(names[n] for n in rest), max(names[n] for n in rest)
        out.append("| Other runtime/library | %d | `0x%05x–0x%05x` |" % (len(rest), lo, hi))
    out.append("")
    out.append("> Library provenance, as linked — none of this layer is the game's own code, and each "
               "attribution is from the distribution's own documents (see `tools/sozobon/README.md`): "
               "crt0 + string/mem + long-math = **dLibs v1.2, Dale Schumacher** "
               "(`tools/sozobon/LIB/DLIBS.A`; the binary carries its `dLibs v1.2` banner at file offset "
               "`0x13c`); FFP float = **FPLIB 2.0's arithmetic, David Brooks, over Sozobon's own FFP "
               "runtime, Johann Ruegg** "
               "(`tools/sozobon/LIB/LIBM.A` — except `fpconv.o`, whose copy here is a different source "
               "revision, so `src/asm/ffp.s` supplies those four routines as object ASM14); AES/VDI "
               "bindings = **GEMFAST 1.3, Ian Lepore** (`tools/sozobon/GEMFST13`) — 1.2 is in the tree "
               "too and is NOT the one: its members are a different size. The compiler is Andrews, Ruegg "
               "and Treat's and the fork the game was built with is Lepore's again, so two of the four "
               "pieces this binary is made of are his.")
    out.append("")

    out.append("## Data model")
    out.append("")
    for line in [
        "- **`sim_map` — `TILE_TYPE[12000]`** (120×100, column-major), reached through the "
        "`map_col_ptrs[x][y]` column-pointer table. Each cell: low 10 bits = tile id "
        "(`TILE_TYPEMASK`), high bits = flags (`TILE_ZONE`/`TILE_ANIM`/`TILE_BULLDOZABLE`/"
        "`TILE_BURNABLE`/`TILE_CONDUCT`/`TILE_POWERED`).",
        "- **Overlay maps** — five 60×50 `byte` grids at half resolution (population density, "
        "traffic, pollution, land value, crime), plus four **15×13 `short`** maps at eighth "
        "resolution — one cell per 8×8 tiles — for fire and police coverage, rate of growth and "
        "commercial rate. All are stored X-outer, the same sense as the main map, and none of them "
        "is in a save file: they are rebuilt after a load.",
        "- **History graphs** — six `short[240]` trend series (res/com/ind/crime/pollution/money) "
        "at 10-year and 120-year scales.",
        "- **City file** — a flat 27,248-byte `.CTY`/`.PSN` image (`CITYMCRP` magic) scattered "
        "into memory through `table_cityfile`; see the city-file-format notes.",
        "- **RNG state** — three independent additive generators (`g_sprite_rng` / `g_mapgen_rng` / "
        "`g_sim_rng`) sharing the `rand_core` tail in `asm/rng.s`.",
    ]:
        out.append(line)
    out.append("")

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    open(OUT, "w").write("\n".join(out) + "\n")
    print("wrote %s  (%d modules, %d lib fns)" %
          (os.path.relpath(OUT, ROOT), sum(len(m) for _, _, m in LAYERS), len(lib_funcs)))

if __name__ == "__main__":
    main()
