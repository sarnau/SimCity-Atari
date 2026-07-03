# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this repository is

Reverse engineering of **SimCity for the Atari ST** (`simcity/SIMCITY.PRG`, 10 Jun 1990, ~252 KB). This is
not a buildable codebase — there is no source, build, lint, or test system. "Development" means analyzing the
binary inside **Ghidra**, driven programmatically through the **GhidraMCP HTTP API**. The repo holds the game
data files; the analysis (names, types, comments) lives in the Ghidra project database, and the accumulated
findings live in the auto-loaded memory files (see "Knowledge base" below).

Repo contents: `simcity/SIMCITY.PRG` (the executable), `simcity/SIMCITY.RSC` (GEM resource file: 411 objects,
34 dialog/menu trees), `*.CTY`/`*.PSN` save files (27248-byte city files), `simcity.scp` (Applesauce disk image).

The binary was built with **Sozobon C + dLibs v1.2** — this shapes everything (see conventions).

## The working setup: Ghidra + GhidraMCP HTTP API

Ghidra runs with the GhidraMCP plugin, exposing a full REST API at **http://127.0.0.1:8089**. This is the
primary tool — use `curl`/Python over HTTP, not just the MCP-surfaced tool subset (the HTTP API has ~176
endpoints; MCP exposes only a fraction). Conventions:

- **Reads = GET with query params:** `/decompile_function?address=0x3272c`, `/disassemble_function`,
  `/list_functions?limit=5000` (default page is ~100 — always pass a big limit), `/list_methods`,
  `/list_segments`, `/list_data_types`, `/list_globals`, `/read_memory?address=0x30000&length=16`,
  `/get_xrefs_to?address=0x...`, `/get_function_metrics`.
- **Writes = POST with a JSON body** (query params are IGNORED on write endpoints — a common trap):
  - `/rename_function_by_address {function_address, new_name}`
  - `/set_function_prototype {function_address, prototype}`  (C decl string)
  - `/create_function {address}`, `/delete_function {address}`
  - `/create_label {address, name}` (undefined addresses); `/rename_data {address, newName}` (defined data — note **`newName`**, camelCase)
  - `/apply_data_type {address, type_name}`  (e.g. `"short[240]"`, `"OBJECT *"`, an enum/struct name)
  - `/set_function_prototype`, `/set_local_variable_type {function_address, variable_name, new_type}`
  - `/create_struct {name, fields:[{name,type}]}`, `/create_enum {name, size, values:{NAME:val}}`,
    `/delete_data_type {type_name}`
  - `/set_plate_comment {function_address, comment}`, `/set_disassembly_comment {address, comment}`
  - `/create_memory_block {name, address, size}`

The plugin acts on the currently-open program; there is **no HTTP endpoint to import a file or run a script** —
those steps happen in the Ghidra GUI (see below).

Test the connection: `curl -s http://127.0.0.1:8089/check_connection`.

## Loading / (re)building the Ghidra project

Ghidra has no built-in GEMDOS `.PRG` loader, so loading + relocation is done by a script run once from
**Ghidra → Window → Script Manager** (category `Atari`). Scripts live in `~/ghidra_scripts/`:

- **`SimCityLoader.java`** — imports `SIMCITY.PRG`, parses the GEMDOS header + relocation table, lays out the
  segments and applies all 4818 fixups (delta = TEXT base). This defines the address map:
  | Block | Range | |
  |---|---|---|
  | `basepage` | `0x2FF00–0x30000` | 128-byte GEMDOS basepage |
  | `TEXT` (RX) | `0x30000–0x43B26` | code; entry `_start` @ `0x30000`, `main` @ `0x3272C` |
  | `DATA` (RW) | `0x43B26–0x6D926` | initialized data |
  | `BSS` (RW) | `0x6D926–0x8A038` | zero-init (~116 KB — SimCity uses all-static memory, no malloc) |
  | `LOWMEM` | `0x0–0x7FF` | Atari ST system variables |
  | `IO` | `0xFF0000–0xFFFFFF` | hardware registers |
- **`SimCityExportFuncs.java`** — dumps every function (bytes, callees, string refs, trap numbers) to
  `simcity_funcs.json` for offline pattern-matching.
- **`SimCityXbiosOverride.java`** — applies per-call-site signature overrides to the variadic `xbios()` calls.

Ghidra language: **68000:BE:32:default** (Motorola 68000, big-endian).

## Binary architecture (the big picture)

The code is layered; the bottom layers are compiler/OS library code, the top layers are the game.

1. **Sozobon/dLibs runtime** (crt0 + libc). `_start` (dLibs `DSTART.S`) at `0x30000`, the trap dispatchers
   `gemdos`/`bios`/`xbios`/`bdos` (`0x300BA`+), string/mem (`strcpy`, `memcpy`, …), the 68000 long-math
   helpers (`ldiv`/`lmul`/…), and the **Sozobon FFP floating-point library** (`fp_add`/`fp_mul`/`fp_itof`… at
   `0x438xx`, used for the RCI demand math).
2. **GEM binding library** (a separate lib, not dLibs) at the tail of TEXT (~`0x43122`+). AES via `trap #2`
   d0=0xC8, VDI via d0=0x73. ~46 AES wrappers (`appl_*`, `menu_*`, `objc_*`, `form_*`, `wind_*`, …) and the
   VDI wrappers dispatch through gates (`aes_call`, `vdi_ctrl`). Struct `OBJECT`, `PARMBLK`; enums
   `OBJ_TYPE`/`OBJ_FLAGS`/`OBJ_STATE`/`GRAF_CURSOR`/`WIND_FIELD`.
3. **GEM application layer** — the window system (`create_window`/`open_window`/… over a `WINDOW[4]` table),
   dialog/menu handlers, event loops. Dialogs map to `SIMCITY.RSC` trees (e.g. `run_evaluation_dialog` = tree 13,
   `setup_budget_dialog` = tree 14).
4. **Simulation core** (the Micropolis engine). `sim_loop` → `map_scan` (full 120×100) → `process_map_tile`
   dispatch by tile → `do_road_tile`/`do_service_zone`/`do_residential`/`do_commercial`/`do_special_zone`;
   `do_sim_init` runs the overlay scans (pop-density, pollution, land-value, crime, smoothing); `sim_frame`
   computes RCI demand in FFP floats. Power is inline per tile (`update_tile_power`, the `0x8000` tile bit),
   not a separate flood-fill.
5. **Rendering.** Tiles/sprites are drawn into an offscreen bitmap (`draw_map_tile`, `draw_sprite` →
   `blit_offscreen`), then a GEM USERDEF callback `ud_draw_image` copies it to the screen via `blit_bitmap`
   (4-plane masked BitBlt to `g_screen_base`).

Data model: `sim_map` (`short[12000]`, 120×100) with `map_col_ptrs[x][y]` accessors; `TILE_FLAGS` bit layout
(`TILE_TYPEMASK=0x3ff`, `TILE_POWERED=0x8000`, …); 60×50 `byte[3000]` overlay maps (`g_pop_density`,
`g_traffic_density`, `g_pollution`, `g_land_value`, `g_crime`); `short[240]` history graphs (`hist_res`, …).

## Conventions when adding names/types

- **Sozobon `int` is 16-bit.** Use `short` for `int`-typed params/returns; pointers are 4 bytes; args are
  cdecl, packed on the stack. Don't use `int` (Ghidra treats it as 4 bytes) for what the source called `int`.
- **Atari hardware uses the 24-bit address convention** in this binary: `0x00FF8xxx` (e.g. YM2149 sound at
  `psg_select`/`psg_write` `0xFF8800/2`), **not** the sign-extended `0xFFFF8xxx`.
- The variadic OS dispatchers (`gemdos`/`bios`/`xbios`) take the function number as the first arg; `xbios`'s is
  typed with the `XBIOS_FN` enum so call sites read `xbios(Setpalette, …)`.

## Knowledge base

Detailed, address-level findings accumulate in the auto-loaded memory index (`MEMORY.md`) — the per-topic files
(`simcity-*.md`) are the source of truth for the load recipe, HTTP API, dLibs progress, city-file format,
GEM/AES/VDI map, XBIOS, simulation, rendering, and the ST hardware map. Consult and update these as work
progresses; verify a recalled address still resolves in Ghidra before relying on it.
