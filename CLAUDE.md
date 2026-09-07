# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this repository is

Reverse engineering of **SimCity for the Atari ST** (`simcity/SIMCITY.PRG`, 10 Jun 1990, ~252 KB), in two
tracks that feed each other:

1. **The annotated disassembly** — names, prototypes, structs and comments in a **Ghidra** database, driven
   through the **GhidraMCP HTTP API**. `recon/ghidra_export.json` is the snapshot the rest of the tree reads.
2. **The source reconstruction** — `src/*.c` (K&R C) and `src/asm/*.s` (68000), which **rebuilds the shipped
   binary byte for byte** through the original 1990 toolchain. `make all` is the gate.

So this *is* a buildable codebase, and the build is also the strongest check on the analysis: a change that
alters a single byte fails immediately.

Repo contents: `simcity/` (the executable, the GEM resource file, `*.CTY`/`*.PSN` city saves, and
`simcity.scp`, an Applesauce image of the media) · `src/` + `include/` (the reconstruction) · `tools/`
(the period toolchain, a ROM-free 68000 emulator to run it, and the Hatari harness) · `recon/` (the build,
comparison and verification tools) · `docs/` (mostly generated — `make docs`).

The binary was built with **HSC's fork of Sozobon C** ("Sozobon 1.33i": `hcc` v121 + the `top` v123
optimiser, Ian Lepore's fork of Andrews/Ruegg/Treat's compiler) and linked against three public-domain
libraries: **dLibs v1.2** (Dale Schumacher), the float library (FPLIB 2.0's arithmetic by David Brooks over
Sozobon's own FFP runtime by Johann Ruegg) and the **GEMFAST 1.3** AES/VDI bindings (Lepore again). This shapes everything (see conventions). Attributions come from the
distribution's own documents — `tools/sozobon/README.md` cites them; do not "improve" them from the web.

## Building and verifying

```sh
make all      # the whole gate: compile, verify the asm, link, compare against SIMCITY.PRG
make link     # the real link (hcc -> top123 -> jas -> Sozobon ld); prints "vs shipped"
make prg      # the same objects placed at their original addresses; exits non-zero unless identical
make docs     # regenerate docs/ARCHITECTURE.md, FUNCTIONS.md, DATA-MODEL.md
```

**The rule: `make all` must stay green.** Both `make link` and `make prg` reproduce `SIMCITY.PRG` exactly
(257,576 bytes, sha256 `24a21af6…88571d`), by two independent routes, and that is the property every change
has to preserve. It is cheap to check — run it before claiming anything works. The details are in
**docs/VERIFICATION.md**; how it was reached is **docs/BYTE-IDENTICAL-LINK.md**; running the result on an
emulated ST is **tools/hatari/**.

Things that will bite:

- **The compiler is `tools/hsc/HCC.TTP`, not the stock Sozobon one beside it.** They compile the same source
  to different code. `top123` runs on the *host* between the compile and assemble passes.
- **`register` declarations are not decoration.** They decide which values live in `d3`–`d7`/`a3`–`a5`, and
  therefore most of the instruction stream. Dropping one changes the output.
- **DRI symbols truncate to 8 characters including the leading underscore**, and the linker merges two that
  collide *without saying so* — that is how `sound_stop` came to call itself. Names in the reconstruction are
  sometimes deliberately odd (`messa_once_sen`, `updat4_title`) for exactly this reason; don't "fix" them.
  `make verify-asm-syms` catches the asm side.
- **Where a global is declared decides its address.** A `static` goes into that module's `.bss` section, a
  file-scope definition becomes a common, and Sozobon LD lays every `.bss` section down first and the commons
  after — so the two halves are far apart. Moving a declaration between files, or past another declaration,
  moves it in BSS.

## The analysis side: Ghidra + GhidraMCP HTTP API

Ghidra runs with the GhidraMCP plugin, exposing a full REST API at **http://127.0.0.1:8089**. This is the
primary tool — drive it over HTTP **from Python**, not just the MCP-surfaced tool subset (the HTTP API has
~176 endpoints; MCP exposes only a fraction). Conventions:

- **Reads = GET with query params:** `/decompile_function?address=0x3272c`, `/disassemble_function`,
  `/list_functions?limit=5000` (default page is ~100 — always pass a big limit), `/list_methods`,
  `/list_segments`, `/list_data_types`, `/list_globals`, `/read_memory?address=0x30000&length=16`,
  `/get_xrefs_to?address=0x...`, `/get_function_metrics`.
- **Writes = POST with a JSON body** (query params are IGNORED on write endpoints — a common trap).
  **A rejected write still answers HTTP 200**, with `{"error": ...}` in the body: the status code
  proves nothing, so read the body. The address key is not uniform — `rename_function_by_address` and
  `set_function_prototype` take `function_address`, while `set_plate_comment` and
  `set_disassembly_comment` take `address` (probed 2026-09-06). Endpoints:
  - `/rename_function_by_address {function_address, new_name}`
  - `/set_function_prototype {function_address, prototype}`  (C decl string)
  - `/create_function {address}`, `/delete_function {address}`
  - `/create_label {address, name}` (undefined addresses); `/rename_data {address, newName}` (defined data — note **`newName`**, camelCase)
  - `/apply_data_type {address, type_name}`  (e.g. `"short[240]"`, `"OBJECT *"`, an enum/struct name)
  - `/set_function_prototype`, `/set_local_variable_type {function_address, variable_name, new_type}`
  - `/create_struct {name, fields:[{name,type}]}`, `/create_enum {name, size, values:{NAME:val}}`,
    `/delete_data_type {type_name}`
  - `/set_plate_comment {address, comment}` — **not** `function_address`, unlike its siblings;
    `/set_disassembly_comment {address, comment}`
  - `/create_memory_block {name, address, size}`

The plugin acts on the currently-open program; there is **no HTTP endpoint to import a file or run a script** —
those steps happen in the Ghidra GUI (see below).

Test the connection with **Python, never `curl`**:

```python
import urllib.request; urllib.request.urlopen("http://127.0.0.1:8089/check_connection", timeout=10).read()
```

`curl` and `nc` are blocked in the agent's tool sandbox and fail exactly like a refused connection — empty
output, `%{http_code}` 000, "port closed" — while the plugin is answering fine. A failed `curl` is evidence
about the sandbox, not about Ghidra; this cost a wrong "Ghidra is not running" in a commit message on
2026-09-06.

**Nothing in the build or the verification needs Ghidra running** — they read `recon/ghidra_export.json` and
compute the reference bytes from `SIMCITY.PRG` itself. Ghidra is needed only to *change* the analysis.

Keeping the snapshot and the database in step, in both directions:

- `recon/export_ghidra.py` dumps the database to the snapshot (516 functions, 855 globals, 54 enums, 29
  structs as of 2026-09-07; it re-decompiles everything, so it takes a few minutes).
- `recon/reapply_plates.py` pushes the other way, for a comment corrected in the snapshot while Ghidra was
  closed: list the address in `recon/pending_plates.json` and it applies, verifies and clears it. **A plate in
  the snapshot is the comment as the decompiler RENDERS it, `/* */` included, while Ghidra stores the bare
  body** — push it back verbatim and the comment ends up containing its own markers. The script strips them,
  sends flowing text (Ghidra reflows to its own width), and fails the read-back if a marker survives.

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

Layers 1 and 2 are **not the game's code** — 179 of the 516 functions are library, placed from the archives
in `tools/sozobon/` rather than reconstructed. Renaming or "cleaning" them is wasted work.

1. **dLibs v1.2 runtime** (Dale Schumacher; crt0 + libc). `_start` (dLibs `DSTART.S`) at `0x30000`, the trap
   dispatchers `gemdos`/`bios`/`xbios`/`bdos` (`0x300BA`+), string/mem (`strcpy`, `memcpy`, …), the 68000
   long-math helpers (`ldiv`/`lmul`/…), and the **FFP floating-point library** at `0x438xx`, used for the RCI
   demand math. That library is two people's work: the arithmetic (`fp_add`/`fp_mul`/`fp_div`/`fp_cmp`) is
   David Brooks's FPLIB 2.0, the conversions (`fp_itof`/`fp_ftoi`/`fp_ultof`/`fp_ftoul`, the `fpconv.o` member)
   are Sozobon's own FFP runtime by Johann Ruegg — which is why `fpconv.o` is the one member whose copy here is
   a different revision, and the one the tree supplies itself as `src/asm/ffp.s`/ASM14.
2. **GEM binding library — GEMFAST 1.3** (Ian Lepore; a separate lib, not dLibs) at the tail of TEXT
   (~`0x43122`+). AES via `trap #2` d0=0xC8, VDI via d0=0x73. 51 AES wrappers (`appl_*`, `menu_*`, `objc_*`,
   `form_*`, `wind_*`, …) and 27 VDI ones, all dispatching through gates (`aes_call`, `vdi_ctrl`).
   Struct `OBJECT`, `PARMBLK`; enums
   `OBJ_TYPE`/`OBJ_FLAGS`/`OBJ_STATE`/`GRAF_CURSOR`/`WIND_FIELD`.
3. **GEM application layer** — the window system (`create_window`/`open_window`/… over a `WINDOW[4]` table),
   dialog/menu handlers, event loops. Dialogs map to `SIMCITY.RSC` trees (e.g. `run_evaluation_dialog` = tree 13,
   `setup_budget_dialog` = tree 14).
4. **Simulation core** (the Micropolis engine). `sim_task` → `map_scan` (full 120×100) → `process_map_tile`
   dispatch by tile → `do_road_tile`/`do_service_zone`/`do_residential`/`do_commercial`/`do_special_zone`;
   `do_sim_init` runs the overlay scans (pop-density, pollution, land-value, crime, smoothing); `sim_frame`
   computes RCI demand in FFP floats. Power **is** a flood fill — Micropolis's DoPowerScan, in
   `src/asm/power.s`: `do_power_scan` walks the conductive tiles (`CONDBIT` `0x4000`) off the
   `power_stack_x`/`_y` pair, marking `g_power_map`, with a per-plant cell budget (700 coal / 2000 nuclear)
   whose exhaustion raises the brownout message. `update_tile_power` is the per-tile read of that result
   (the `0x8000` tile bit), not the propagation.
5. **Rendering.** A map tile is **8×8 pixels in four planes, 32 bytes** — eight rows of one longword, each
   long being the four plane bytes of that row, blitted with a single `movep.l` (which is why the JAS movep
   bug blanked the whole view). `draw_map_tile` and `draw_sprite` → `blit_offscreen` draw into
   `g_map_offscreen`, **256×152 = 19456 bytes = 19 tile rows**; the MFDB beside it says 160 and nothing reads
   that field. A GEM USERDEF callback `ud_draw_image` then copies it to the screen via `blit_bitmap` (4-plane
   masked BitBlt to `g_screen_base`), bounded by the object rect, not the MFDB. The minimap is the same
   machinery at three scales into one 128×108 bitmap: 1 px per tile, 2×2 per 60×50 overlay cell, and one 8×8
   glyph from `map_icon8_bitmaps` per 15×13 coverage cell.
   **`btst #10` is `TILE_ZONE` (0x400), not animation** (`TILE_ANIM` is 0x800) — three comments in this tree
   said otherwise before 2026-09-06, so check the bit against `TILE_FLAGS` before believing any of them.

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

## Committing

Never commit `SimCity.rep` churn (the Ghidra database rewrites itself constantly) or the
`tools/sozobon/GEMFST12`/`GEMFST13` archives:

```sh
git add -A ':!SimCity.rep' ':!tools/sozobon/GEMFST12' ':!tools/sozobon/GEMFST13'
```

## Knowledge base

Detailed, address-level findings accumulate in the auto-loaded memory index (`MEMORY.md`) and its per-topic
files: the simulation core and rendering pipeline, the GEM binding (GEMFAST 1.3) and the app layer over it,
the task scheduler, the sound driver, the city-file format, the copy protection, XBIOS usage, the ST hardware
map, and the dLibs/FPLIB identification. The load recipe and the HTTP API are in this file instead — above.

Consult and update these as work progresses; verify a recalled address still resolves — in
`recon/ghidra_export.json` or the address comments in `include/simcity.h`, neither of which needs Ghidra
running — before relying on it. The notes that predate the byte-identical rebuild say so in a provenance
line: where `src/`, `include/simcity.h` or the generated `docs/` cover the same ground, those win.

The store is itself a git repo, pushed to a private GitHub remote, and hooks commit every write to it and
push once a turn (`hooks/README.md` there) — so it needs no hand-committing.
