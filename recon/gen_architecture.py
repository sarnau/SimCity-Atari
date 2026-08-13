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
import os, re, json, glob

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
 ("Simulation core", "The Micropolis engine: the per-tick map sweep and everything it drives.", [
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
 ]),
 ("Rendering", "Tiles/sprites composited offscreen, then blitted to the GEM screen.", [
    ("render.c",      "the GEM USERDEF image callback, line clipping, map/minimap view boxes, zone/anim tile stampers"),
    ("tiles.c",       "tile predicates / map accessors"),
 ]),
 ("Persistence & data", "The city-file format and the initialized DATA/BSS segment.", [
    ("cityfile.c",    ".CTY/.PSN save/load: the flat 0x6a70-byte scatter/gather + file selector + scenario load"),
    ("data.c",        "initialized DATA-segment globals (tables, tile images, palettes) — from recon/gen_data.py"),
    ("data_art.c",    "artwork/RSC struct globals (IMAGE_*, OBJECT trees, MFDBs) — from recon/gen_data_art.py"),
    ("data_bss.c",    "the zero-init BSS globals (sim_map, overlays, RNG state, task control blocks)"),
 ]),
 ("Audio", "The sound effects layer over the YM2149 driver.", [
    ("sound.c",       "the play_sfx / play_sound / sound_stop wrappers (Super-mode bracketed)"),
 ]),
 ("Hand-written 68000 assembly", "Byte-exact-verified cores that C cannot express (verify_asm.py).", [
    ("asm/connect.s", "the whole connect_tile build/bulldoze/funds subsystem (incl. neutralize_road)"),
    ("asm/render.s",  "the raster primitives: blit_bitmap/_offscreen, draw_map_tile, draw_line, draw_minimap_*, animate_tiles"),
    ("asm/sound.s",   "the David Whittaker YM2149 3-voice sound driver (16 routines)"),
    ("asm/rng.s",     "the three additive RNGs (sprite_rand / mapgen_rand / sim_rand) sharing rand_core"),
    ("asm/geom.s",    "rect_equal (a leaf that happens to be asm)"),
    ("asm/mouse.s",   "show_mouse / hide_mouse (Line-A)"),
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

def load():
    fs = json.load(open(EXPORT))["functions"]
    return {f["name"]: int(f["addr"], 16) for f in fs}

def module_of(names):
    """func name -> src file that defines it (K&R defs in .c; `---- name @` headers in .s)."""
    m = {}
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "*.c"))):
        base = os.path.basename(p)
        for i, l in enumerate(open(p).read().split("\n")):
            mm = re.match(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\(', l)
            if mm and not l.rstrip().endswith(";") and mm.group(1) in names:
                m.setdefault(mm.group(1), base)
    for p in glob.glob(os.path.join(ROOT, "src", "asm", "*.s")):
        base = "asm/" + os.path.basename(p)
        for mm in re.finditer(r'----\s*(\w+)\s*@', open(p).read()):
            if mm.group(1) in names:
                m.setdefault(mm.group(1), base)
    return m

def main():
    names = load()
    mod = module_of(names)                       # func -> file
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
               "below, `%d` in the (unreconstructed) library layer." % (len(names), len(mapped_funcs), len(lib_funcs)))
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

    out.append("### Library layer (original sources, not reconstructed)")
    out.append("")
    out.append("Identified library code that is documented in Ghidra but kept as-is — to be dropped "
               "in from the original library sources, not hand-reconstructed. These are the functions "
               "not owned by any module above:")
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
    out.append("> Library provenance: crt0 + string/mem + long-math = **dLibs 1.2** (Sozobon); "
               "FFP float = **FPLIB 2.0** (David Brooks); AES/VDI bindings = **GEMFAST 1.2** (Ian Lepore).")
    out.append("")

    out.append("## Data model")
    out.append("")
    for line in [
        "- **`sim_map` — `TILE_TYPE[12000]`** (120×100, column-major), reached through the "
        "`map_col_ptrs[x][y]` column-pointer table. Each cell: low 10 bits = tile id "
        "(`TILE_TYPEMASK`), high bits = flags (`TILE_ZONE`/`TILE_ANIM`/`TILE_BULLDOZABLE`/"
        "`TILE_BURNABLE`/`TILE_CONDUCT`/`TILE_POWERED`).",
        "- **Overlay maps** — 60×50 `byte` grids for population density, traffic, pollution, "
        "land value, crime; plus 8×8-cell coverage maps for police/fire/rate-of-growth.",
        "- **History graphs** — six `short[240]` trend series (res/com/ind/crime/pollution/money) "
        "at 10-year and 120-year scales.",
        "- **City file** — a flat 27,248-byte `.CTY`/`.PSN` image (`CITYMCRP` magic) scattered "
        "into memory through `cityfile_table`; see the city-file-format notes.",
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
