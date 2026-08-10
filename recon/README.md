# SimCity Atari ST — C reconstruction (Phase 1)

First-pass source tree generated from the annotated Ghidra database (500 named
functions, 924 typed globals, 51 enums, 24 structs). This is **Track B** of the
reconstruction plan — a faithful, buildable-toward port, not a byte-matching decomp.

## Pipeline
1. `recon/export_ghidra.py` — dumps the live Ghidra DB (via the GhidraMCP HTTP API
   at :8089) to `recon/ghidra_export.json`: every function (decompile + recovered
   prototype + plate comment), global (addr + type), enum (members), struct (fields).
2. `recon/gen_source.py` — generates:
   - `include/ghidra_prelude.h` — Ghidra pseudo-C base types (byte/ushort/uint/…)
   - `include/simcity_types.h` — 51 enums + 24 structs (structs in dependency order)
   - `include/simcity.h` — 924 `extern` globals + 500 function prototypes
   - `src/{00_crt0_dlibs,10_sim_core,20_ui_render,30_gem_fp_lib}.c` — decompiled
     bodies grouped by address band.

Regenerate after more Ghidra work: `python3 recon/export_ghidra.py && python3 recon/gen_source.py`

## Status
- **Headers are close to clean** — real types/enums/structs applied this session.
- **`src/*.c` (band files) are Ghidra pseudo-C** (`undefined4`, `CONCAT22`, register
  artifacts): a *starting point*, NOT yet compilable.
- **Hand-cleaned modules** (Phase 4) live as real named files and supersede the band
  bodies. Done so far: `src/traffic.c` (traffic engine + tile predicates), `src/disasters.c`
  (fire/flood/meltdown/earthquake/explosion), `src/zones.c` (R/C/I zone handlers +
  population helpers), `src/sprites.c` (sprite direction/spawn/draw + train movement), `src/overlays.c`
  (crime scan + the police/terrain box-smoothers), `src/tiles.c` (tile predicates/accessors:
  bounds, pixel->tile, rail/auto-bulldoze tests, power flag, road neutralize), `src/eval.c`
  (R/C/I zone demand scoring), `src/history.c` (the six trend-graph series + rescale),
  `src/problems.c` (city-problem scoring/voting + the SendMessages advisory dispatcher),
  `src/connect.c` (build/connect dispatcher + bulldoze/auto-bulldoze + the funds-register
  transaction) - faithful, readable C with the artifacts removed, using the
  TILE_TYPE/TILE_FLAGS enums (never raw hex). These refine a few prototypes vs the raw
  header, and fixed several Ghidra mislabels along the way (census R/C/I sectors;
  g_pollution_ramp vs g_pollution_average; the MSG enum's 20 negative notice ids; and
  the connect_tile dispatch, which the decompiler had keyed on lay_doze's return
  instead of the command).

## Library provenance (identified & source-matched)
- crt0 + string/mem + long-math = **dLibs 1.2** (Sozobon, Johann Ruegg)
- FFP float = **FPLIB 2.0** (David Brooks) — `fp_add`/`fp_mul`/… in `30_gem_fp_lib`
- AES/VDI bindings = **GEMFAST 1.2** (Ian Lepore)
These should be replaced by their original sources, not reconstructed.

## Next phases (see the session plan)
- P2 data segment (sprites/tiles/palettes/OBJECT trees as C initializers — see
  `extract_artwork.py`), P3 hand-asm modules (blitters, sound driver, the 3 libs),
  P4 clean the C per module (undefined→types, structured control flow, int=16-bit),
  P5 toolchain + Hatari verify.
