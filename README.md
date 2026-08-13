# SimCity — Atari ST Reverse Engineering

Reverse engineering of **SimCity for the Atari ST** (Maxis/Infogrames, 1989–1990), the Atari port of Will
Wright's *Micropolis* engine. The goal is a fully annotated disassembly: every library and game function
named and typed, the data structures declared, and the architecture documented.

The binary being analyzed is `simcity/SIMCITY.PRG` (dated 10 Jun 1990, ~252 KB), a GEMDOS executable built with
the **Sozobon C** compiler and the public-domain **dLibs v1.2** runtime. Credits embedded in the resource
file: *Concept & design: Will Wright · Atari ST programming: Mark Roll · Atari ST sound: David Whittaker*.

## Repository contents

| Path | Description |
|------|-------------|
| `simcity/SIMCITY.PRG` | The game executable (68000, GEMDOS `.PRG`) |
| `simcity/SIMCITY.RSC` | GEM resource file — 411 objects, 34 dialog/menu trees |
| `simcity/*.CTY`, `*.PSN` | City / scenario save files (27 248-byte format) |
| `simcity.scp` | Applesauce disk image of the original media |
| `CLAUDE.md` | Working guide for the Ghidra + GhidraMCP analysis workflow |

## Approach

Analysis is done in **Ghidra** (language `68000:BE:32`), driven programmatically through the **GhidraMCP** HTTP
API. Because Ghidra has no built-in GEMDOS `.PRG` loader, the binary is imported and relocated by a helper
script that parses the GEMDOS header and applies all 4 818 relocation fixups, producing this memory map:

| Block | Range | |
|-------|-------|---|
| `TEXT` | `0x30000–0x43B26` | code (entry `_start` @ `0x30000`, `main` @ `0x3272C`) |
| `DATA` | `0x43B26–0x6D926` | initialized data |
| `BSS`  | `0x6D926–0x8A038` | zero-init data (~116 KB — the game uses all-static memory, no `malloc`) |
| `LOWMEM` | `0x0–0x7FF` | Atari ST system variables |
| `IO` | `0xFF0000–0xFFFFFF` | hardware registers |

Findings (function names, prototypes, structs, enums, comments) are applied directly to the Ghidra database.
The subsystem map — layers, the reconstructed modules in each, their address ranges, and the data model — is
in **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)**; a browsable index of all 502 named functions (load
address, prototype, one-line summary) is in **[docs/FUNCTIONS.md](docs/FUNCTIONS.md)**. Both regenerate with
`make docs`.

## What's been mapped

**Library / runtime layers**
- **dLibs / Sozobon runtime** — the `DSTART.S` startup, the `gemdos`/`bios`/`xbios`/`bdos` trap dispatchers,
  the string/memory routines, the 68000 long-math helpers, and the Sozobon **FFP floating-point library**
  (`fp_add`/`fp_mul`/`fp_itof`…), which the game uses for its demand math.
- **GEM binding library** — ~46 AES wrappers (`appl_*`, `menu_*`, `objc_*`, `form_*`, `wind_*`, `graf_*`,
  `rsrc_*`) and the VDI wrappers, with the `OBJECT`, `PARMBLK` structures and GEM enums declared.
- **Atari ST hardware** — low-memory system variables and the I/O area (video shifter, YM2149 sound, MFP 68901,
  ACIA) declared with correct names and types.

**Game layers**
- **GEM application** — the window system (a 4-slot `WINDOW` table), dialogs (mapped to their `SIMCITY.RSC`
  trees: About, Budget, Evaluation, New City, Select Speed, scenario picker…), menus, and event loops.
- **Simulation core** (the Micropolis engine) — `sim_loop` → `map_scan` (120×100) → per-tile handlers for
  roads, R/C/I zones, service and special zones; the overlay scans for population density, traffic, pollution,
  land value, crime; the RCI demand valves; and inline power propagation.
- **Rendering** — tiles and sprites composited into an offscreen bitmap, then blitted to the screen by a GEM
  USERDEF callback via a 4-plane masked BitBlt.

**Data formats**
- The `.CTY`/`.PSN` **city-file format**: a flat 27 248-byte image (`CITYMCRP` magic) — 128-byte header, six
  240-entry history graphs, a scalar-state block, and the 120×100 tile map — scattered into memory through a
  section-descriptor table. Fully documented in **[docs/DATA-MODEL.md](docs/DATA-MODEL.md)** (`make datamodel`).
- The in-memory tile map (`short[12000]`, column-major) with its `TILE_FLAGS` bit layout, and the 60×50 byte
  overlay maps.

## Building & verifying

Alongside the annotated disassembly there is a **Track B reconstruction** — clean K&R C (`src/*.c`) plus
byte-exact 68000 assembly (`src/asm/*.s`). Two commands check it, and both are expected to pass:

```sh
make check        # compile all C modules with Sozobon C on the host (ROM-free 68000 emulator, ~10s)
make verify-asm   # assemble each hand-asm routine and diff it byte-for-byte against SIMCITY.PRG
```

`make check && make verify-asm` is the one-shot gate (currently green: 0 errors / 0 warnings, 47/47 asm
routines byte-exact). See **[docs/VERIFICATION.md](docs/VERIFICATION.md)** for details and prerequisites.

### Toward a linked binary

An experimental track (`make link`, `tools/stemu/link.sh`) drives the reconstruction through the original
Sozobon toolchain + dLibs/GEMFAST/FFP libraries to link a `SIMCITY.PRG`. It now produces a **complete,
valid 275 KB GEMDOS executable** (magic `0x601a`, real relocation table; segment sizes bracket the shipped
original) with **no stubs**: every C module, all data, the glue layer, and **all six hand-asm modules** are
real code — five translated to Sozobon `jas`, and `sound.s` reconstructed as a byte-exact `dc.b` region
(verified: differs from the original in only the 10 relocated addresses). What remains is *running* it:
that needs Hatari + a licensed TOS ROM (stemu has no AES/VDI), then runtime debugging. A *byte-identical*
rebuild is a separate, harder goal — the C is a faithful readable reconstruction, **not a byte-matching
decompilation** (~7% byte-match by `recon/measure_c_match.py`). Full status in
**[docs/RUNNABLE-BUILD.md](docs/RUNNABLE-BUILD.md)**.

## Status

Work in progress. The runtime/library layers and the core simulation and rendering pipelines are named and
typed; remaining work is deeper game logic (disasters, traffic path-finding, budget/scoring) and the long tail
of application functions.
