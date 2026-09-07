# SimCity — Atari ST Reverse Engineering

Reverse engineering of **SimCity for the Atari ST** (Maxis/Infogrames, 1989–1990), the Atari port of Will
Wright's *Micropolis* engine — an annotated disassembly (every library and game function named and typed,
the data structures declared, the architecture documented) and, from that, a source reconstruction.

**The reconstruction rebuilds the game byte for byte.** `make link` compiles `src/*.c` and `src/asm/*.s`
with the original 1990 toolchain — HSC/Sozobon `hcc`, `top123`, `jas` and Sozobon `ld`, running under an
emulator — and the `SIMCITY.PRG` that comes out is the shipped one, all 257 576 bytes of it,
sha256 `24a21af6…88571d`.

The binary being analyzed is `simcity/SIMCITY.PRG` (dated 10 Jun 1990, ~252 KB), a GEMDOS executable built
with **HSC** — Ian Lepore's enhanced Sozobon fork, then called *Sozobon C v1.33i*: `hcc` v121 plus the `top`
v123 optimiser — over Sozobon C (Tony Andrews, Johann Ruegg, Joe Treat), and linked against three
public-domain libraries: **dLibs v1.2** (Dale Schumacher), the float library — **FPLIB 2.0**'s arithmetic
(David Brooks) over **Sozobon's own FFP runtime** (Johann Ruegg) — and the **GEMFAST 1.3** AES/VDI bindings
(Lepore again). Pinning that exact toolchain, rather than
stock Sozobon, is what turned a 7 % byte match into an identical file. Credits
embedded in the resource file: *Concept & design: Will Wright · Atari ST programming: Mark Roll · Atari ST sound: David Whittaker*.

## Repository contents

| Path | Description |
|------|-------------|
| `simcity/SIMCITY.PRG` | The game executable (68000, GEMDOS `.PRG`) |
| `simcity/SIMCITY.RSC` | GEM resource file — 411 objects, 34 dialog/menu trees |
| `simcity/*.CTY`, `*.PSN` | City / scenario save files (27 248-byte format) |
| `simcity.scp` | Applesauce disk image of the original media (the Infogrames/FR release) |
| `sim_city_maxis.stx` | Pasti dump of the US (Maxis) release — a second disk, extracted by `recon/stx_extract.py` |
| `Simcity_Classic.sit` | SimCity Classic 1.5 for the Macintosh, for comparison — see [docs/PORT-COMPARISON.md](docs/PORT-COMPARISON.md) |
| `src/*.c`, `src/asm/*.s` | The reconstruction — K&R C and hand-written 68000 |
| `include/` | Globals, prototypes and types, each carrying its original address |
| `tools/sozobon`, `tools/hsc` | The period toolchain the rebuild runs |
| `tools/stemu` | A ROM-free 68000 emulator that runs it on the host |
| `tools/hatari` | Running and driving the result on an emulated ST |
| `recon/` | The measurement tools — the build, the comparisons, the verifiers |
| `docs/` | Architecture, function index, data model, verification and link write-ups (`make docs`) |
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

Findings (function names, prototypes, structs, enums, comments) are applied directly to the Ghidra database,
and `recon/ghidra_export.json` is a dump of it that everything else reads — so the build, the verifiers and
`make docs` never need Ghidra running.
The subsystem map — layers, the reconstructed modules in each, their address ranges, and the data model — is
in **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)**; a browsable index of all 516 named functions (load
address, prototype, one-line summary) is in **[docs/FUNCTIONS.md](docs/FUNCTIONS.md)**. Both regenerate with
`make docs`.

## What's been mapped

**Library / runtime layers** — 179 of the 516 functions, none of them the game's own code. The
attributions below come from the distribution's own documents, which are in `tools/sozobon/`.
- **dLibs v1.2 / Sozobon runtime** (Dale Schumacher) — the `DSTART.S` startup, the
  `gemdos`/`bios`/`xbios`/`bdos` trap dispatchers, the string/memory routines and the 68000 long-math
  helpers; plus the float library the game's demand math runs on — FPLIB 2.0's arithmetic (David Brooks) over
  Sozobon's own FFP conversions (Johann Ruegg).
- **GEM binding library — GEMFAST 1.3** (Ian Lepore) — 51 AES wrappers (`appl_*`, `menu_*`, `objc_*`,
  `form_*`, `wind_*`, `graf_*`, `rsrc_*`, `evnt_*`) and 27 VDI ones, with the `OBJECT`, `PARMBLK`
  structures and GEM enums declared.
- **Atari ST hardware** — low-memory system variables and the I/O area (video shifter, YM2149 sound, MFP 68901,
  ACIA) declared with correct names and types.

**Game layers**
- **GEM application** — the window system (a 4-slot `WINDOW` table), dialogs (mapped to their `SIMCITY.RSC`
  trees: About, Budget, Evaluation, New City, Select Speed, scenario picker…), menus, and event loops.
- **Simulation core** (the Micropolis engine) — `sim_task` → `map_scan` (120×100) → per-tile handlers for
  roads, R/C/I zones, service and special zones; the overlay scans for population density, traffic, pollution,
  land value, crime; the RCI demand valves in FFP floats; and the power flood fill (`do_power_scan`, Micropolis's
  DoPowerScan) walking the conductive tiles from each plant on a per-plant cell budget.
- **Rendering** — 8×8 four-plane tiles (32 bytes each, one longword per row, written with `movep.l`) and
  sprites composited into a 256×152 offscreen bitmap, then blitted to the screen by a GEM USERDEF callback via
  a 4-plane masked BitBlt.

**Data formats**
- The `.CTY`/`.PSN` **city-file format**: a flat 27 248-byte image (`CITYMCRP` magic) — 128-byte header, six
  240-entry history graphs, a scalar-state block, and the 120×100 tile map — scattered into memory through a
  section-descriptor table. Fully documented in **[docs/DATA-MODEL.md](docs/DATA-MODEL.md)** (`make datamodel`).
- The in-memory tile map (`short[12000]`, column-major) with its `TILE_FLAGS` bit layout, and the 60×50 byte
  overlay maps.

## Building & verifying

The reconstruction is clean K&R C (`src/*.c`) plus byte-exact 68000 assembly (`src/asm/*.s`) for the parts
that were hand-written in 1990. Two commands rebuild it, and both end by comparing the result to the shipped
binary:

```sh
make all    # the whole gate: compile, verify the asm, link, compare against SIMCITY.PRG
```
```sh
make link   # hcc -> top123 -> jas -> Sozobon ld, all under a 68000 emulator; prints "vs shipped"
make prg    # the same objects, placed at their original addresses; exits non-zero unless identical
```

Both produce `SIMCITY.PRG` **byte for byte** — 257 576 bytes, sha256
`24a21af620593c5e4e597cf23f629fca547e0e996b03569817e86caad488571d`. They are deliberately independent
routes to that file: `make prg` lays each object's bytes at the address the original has them and resolves
the fixups, which isolates *what the compiler emitted*; `make link` is the real link, which additionally has
to get every object's order, size and symbol placement right.

The rest of the gate, all green:

| | |
|---|---|
| `make check` | 49 C modules through the period compiler — 0 errors |
| `make verify-asm` | 116/116 hand-asm routines byte-exact against `SIMCITY.PRG` |
| `make verify-jas` | 1424/1424 instruction forms round-trip identically through both assemblers |
| `make verify-asm-syms` | 0 symbols the asm names and the tree spells differently |
| `make verify-relocs` | 0 references resolved to the wrong address |

The analysis is also good for something other than rebuilding.
**[docs/PORT-COMPARISON.md](docs/PORT-COMPARISON.md)** puts this version beside SimCity Classic for
the Macintosh: the same city record minus a 128-byte header (`recon/mac_city.py` converts either
way, and the converted file loads in the shipped 1990 binary), and the same eight scenario cities.
**[docs/SCENARIOS.md](docs/SCENARIOS.md)**
works out what the engine actually rewards in each of the eight scenarios — the win tests are three
lines of C, and the quantities they read (city class, score, crime, traffic average) have exact
formulas, so the strategies are derived rather than folklore.

See **[docs/VERIFICATION.md](docs/VERIFICATION.md)** for prerequisites, and
**[docs/BYTE-IDENTICAL-LINK.md](docs/BYTE-IDENTICAL-LINK.md)** for what it took — the compiler and
optimiser had to be identified exactly, the object boundaries and link order recovered from the address
map, the 25 archive members placed individually, and Sozobon `ld`'s two BSS allocation rules worked out
from measurement. One byte is not the toolchain's: `ld` terminates the relocation chain with a zero and the
shipped file has none, so the release was trimmed after linking, and `link.sh` reproduces that trim as an
explicit post-link step.

Being byte-identical does **not** make the C a decompilation artifact — it is written to be read, and the
comments record what the evidence was. It does mean that where it differs from the original source, the
difference is invisible to this compiler.

### Running it

**[tools/hatari](tools/hatari/)** runs the result on an emulated ST with real TOS 1.04 and GEM:
`mcp-run.sh` drives the game from a script (mouse, keyboard, screenshots, debugger) and `cmpshots.py`
compares frames. Building with `NO_COPY_PROTECTION=1` skips the manual-lookup dialog so a run can go
unattended. Cities saved by the reconstruction load in the shipped binary and render identically.

## Status

The rebuild is complete and the analysis continues. The runtime/library layers, the simulation and the
rendering pipeline are named and typed; the long tail of application logic is still being documented, and
the reconstruction's C is still being made more readable — which it can be freely, since the gate above
says immediately when a change alters a single byte.
