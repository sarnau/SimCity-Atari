# Atari OS API surface of the Sozobon toolchain

Static analysis of the `.TTP` GEMDOS executables in `tools/sozobon/BIN`
(header parse + full-text opcode scan + call-site backtracking). This is the
specification `tools/stemu` implements.

**Scope: `SZADB.TTP` (the debugger) is excluded** — it is the only binary needing
supervisor mode, exception vectors, and screen/palette control. The remaining 13 tools
are AR, BATCHMON, CC, ECHO, GLOBS, HCC, JAS, LD, MAKE, NM, SIZE, SSED, TOP.

## How the calls are made

Every binary is linked against the same dLibs `DSTART.S` crt0. **All OS trap
instructions live in the crt0 only** — there is not a single `trap` anywhere else in
any TEXT segment. Each is a thin variadic dispatcher whose *first* stack argument is
the function number (Sozobon cdecl, `int` = 16-bit):

| entry (offset in TEXT) | dispatcher | instruction |
|---|---|---|
| `0x00D0` | `gemdos()` | `trap #1` |
| `0x00DA` | `bios()`   | `trap #13` |
| `0x00E4` | `xbios()`  | `trap #14` |
| `0x00EE` | `gem()`    | `trap #2` — **0 call sites, dead code** |

Each dispatcher pops the return address to a static, executes the trap, checks for
stack overflow, and returns. Call sites are always `jsr <dispatcher>.l` preceded by
`move.w #<fn>,-(sp)` / `clr.w -(sp)`. Every call site resolved to a literal function
number; none is computed at runtime.

Because the dispatcher pops its own return address *before* the trap, at trap time `A7`
points exactly at the function-number word with arguments following at `A7+2`. The
crt0's inline `Mshrink`/`Pterm` traps have the same shape.

## GEMDOS (`trap #1`) — 21 functions

| # | hex | name | sites | used by |
|---|---|---|---|---|
| 9 | 0x09 | Cconws | 13 | all 13 |
| 14 | 0x0E | Dsetdrv | 1 | BATCHMON |
| 25 | 0x19 | Dgetdrv | 14 | all 13 |
| 26 | 0x1A | Fsetdta | 30 | all 13 |
| 47 | 0x2F | Fgetdta | 15 | all 13 |
| 59 | 0x3B | Dsetpath | 3 | BATCHMON, MAKE |
| 60 | 0x3C | Fcreate | 14 | all 13 |
| 61 | 0x3D | Fopen | 17 | all 13 |
| 62 | 0x3E | Fclose | 21 | all 13 |
| 63 | 0x3F | Fread | 24 | 11 (not CC, ECHO) |
| 64 | 0x40 | Fwrite | 29 | all 13 |
| 65 | 0x41 | Fdelete | 21 | all 13 |
| 66 | 0x42 | Fseek | 45 | all 13 |
| 71 | 0x47 | Dgetpath | 1 | SSED |
| 72 | 0x48 | Malloc | 26 | all 13 |
| 73 | 0x49 | Mfree | 6 | CC, JAS, LD, MAKE, SSED, TOP |
| 74 | 0x4A | Mshrink | — | crt0, inline trap |
| 75 | 0x4B | Pexec | 3 | BATCHMON, CC, MAKE — **mode 0 only** (load & go) |
| 76 | 0x4C | Pterm | 6 | BATCHMON; plus crt0 inline in all |
| 78 | 0x4E | Fsfirst | 15 | all 13 |
| 79 | 0x4F | Fsnext | 1 | MAKE |
| 86 | 0x56 | Frename | 5 | AR, CC, GLOBS, SSED, TOP |
| 87 | 0x57 | Fdatime | 1 | MAKE |

`Mshrink` (74) and `Pterm` (76) additionally appear as **inline traps in the crt0** of
every binary, so they must work before any `jsr` dispatcher call happens.

## BIOS (`trap #13`) — 3 functions

| # | name | sites | notes |
|---|---|---|---|
| 1 | Bconstat | 3 | BATCHMON only; device **2** |
| 2 | Bconin | 3 | BATCHMON only; device **2** |
| 3 | Bconout | 99 | 9 of 13 tools; device **2** always (dLibs `putchar`) |

Only console device 2 (`CON:`) is ever touched. No `Rwabs`, `Getbpb`, `Mediach`,
`Drvmap`, `Kbshift`, `Setexc`.

## XBIOS (`trap #14`) — 1 function

| # | name | sites | notes |
|---|---|---|---|
| 23 | 0x17 | Gettime | 3 | MAKE only (file timestamp comparison) |

## AES / VDI (`trap #2`)

**Not used at all.** The dLibs `gem()` binding is linked into every binary but has zero
call sites.

## Other emulator-relevant findings

- **Pure user mode.** No `Super`/`Supexec`, no `move to/from SR`, no `rte`, no `usp`
  manipulation anywhere in the 13 tools.
- **No exception vectors installed** (`Setexc` was SZADB-only).
- **No Line-A and no Line-F** instructions (raw-scan hits are immediate-operand
  coincidences, confirmed by disassembly).
- **No direct access to ST low-memory system variables** (`_hz_200`, `_v_bas_ad`,
  `_drvbits`, `_sysbase`, …). Verified by filtering every absolute-address operand
  against the relocation table — zero unrelocated references below `0x1000`.
- **No hardware register access** (`0xFF8xxx`). No screen, palette, sound, floppy, or
  keyboard-matrix access.
- **70,994 instructions decode cleanly** across the 13 tools with zero undecodable
  words, using 116 distinct mnemonic forms of a plain 68000 — no 68020+, no FPU.

## For the SZADB debugger (out of scope)

Were it ever needed, `SZADB.TTP` additionally uses GEMDOS `Crawcin`(7) and `Cconis`(11),
BIOS `Setexc`(5), and XBIOS `Physbase`(2), `Getrez`(4), `Setscreen`(5), `Setcolor`(7) —
and genuinely executes `move An,usp` / `rte` at TEXT `0x44E8`–`0x4510` to context-switch
into the debuggee. Its dispatchers sit at `0x00F8`/`0x0102`/`0x010C` rather than the
`0x00D0`/`0x00DA`/`0x00E4` common to the other 13.
