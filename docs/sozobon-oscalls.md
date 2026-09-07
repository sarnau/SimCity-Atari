# Atari OS API surface of the Sozobon toolchain

Static analysis of the `.TTP` GEMDOS executables the build runs (header parse + full-text
opcode scan + call-site backtracking). This is the specification `tools/stemu` implements.
Re-run it with
`python3 recon/oscalls.py tools/hsc/*.TTP tools/sozobon/*.TTP tools/sozobon/BIN/*.TTP` — all three
globs, because `BATCHMON.TTP` and `CCD.TTP` sit in `tools/sozobon/` itself.

**Whose code this is.** Sozobon C is Tony Andrews, Johann Ruegg and Joe Treat's; `tools/hsc` is
Ian Lepore's enhanced fork of it; and every binary in both directories is linked against **dLibs
v1.2, by Dale Schumacher** — so the trap layer analysed below is the same handful of routines from
`DSTART.S` in all sixteen. (Attributions from the distribution's own documents: the Disk Release
`README`, `DOC/DLIBS12.TXT`, `DOC/REL12.TXT`; see `tools/sozobon/README.md`.)

**Two toolchains, not one.** The byte-identical build compiles with **HSC's** `HCC.TTP`
(`tools/hsc`) — a different program from the stock Sozobon compiler beside it — and assembles
and links with the stock `JAS`, `LD` and `MAKE` from `tools/sozobon/BIN`. The `top123`
optimiser runs on the **host** between the two passes, not under stemu, because it cannot run
inside the emulator at all. So stemu has to satisfy both crt0s; the HSC ones are analysed in
their own section below.

**Scope.** Measured on **this tree**, 2026-09-07, over all sixteen binaries: the four in `tools/hsc`
(`HCC`, `JAS`, `TOP`, `TOP123`), the fourteen in `tools/sozobon/BIN`, and `BATCHMON.TTP` and
`CCD.TTP`, **which sit in `tools/sozobon/` itself rather than in `BIN`** — a re-measurement earlier
today globbed only `BIN` and so mislaid them, and wrongly reported that BATCHMON was not in the tree
at all. It is; the original tables were right about it. Reproduce with

    python3 recon/oscalls.py tools/hsc/*.TTP tools/sozobon/*.TTP tools/sozobon/BIN/*.TTP

`HCC`, `JAS` and `TOP` exist in two directories and the union tables merge them **by basename**, so
a row naming `HCC` may be either build — the per-binary listing `recon/oscalls.py` prints first
keeps them apart by dispatcher offset (`0x0d8` HSC, `0x0d0` stock). **`SZADB.TTP` (the debugger) is
out of scope for stemu** — the only binary needing supervisor mode, exception vectors and
screen/palette control — and its debugger-only calls are listed at the end rather than in the
tables. `BATCHMON` and `CCD` are in the census but stemu never runs them: `build.sh` and `link.sh`
drive `HCC`, `JAS`, `LD` and `MAKE` only.

## How the calls are made

Every binary is linked against the same dLibs `DSTART.S` crt0 (dLibs v1.2, Dale Schumacher's —
the same runtime the game itself links, which is why this analysis transfers). **All OS trap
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

## GEMDOS (`trap #1`) — 28 functions

| # | hex | name | sites | used by |
|---|---|---|---|---|
| 2 | 0x02 | Cconout | 4 | HCC JAS TOP TOP123 |
| 9 | 0x09 | Cconws | 22 | all 16 |
| 10 | 0x0A | Cconrs | 1 | CCD |
| 14 | 0x0E | Dsetdrv | 1 | BATCHMON |
| 25 | 0x19 | Dgetdrv | 21 | all 16 |
| 26 | 0x1A | Fsetdta | 42 | all 16 |
| 42 | 0x2A | Tgetdate | 1 | HCC |
| 44 | 0x2C | Tgettime | 1 | HCC |
| 47 | 0x2F | Fgetdta | 21 | all 16 |
| 59 | 0x3B | Dsetpath | 3 | BATCHMON MAKE |
| 60 | 0x3C | Fcreate | 20 | all 16 |
| 61 | 0x3D | Fopen | 30 | all 16 |
| 62 | 0x3E | Fclose | 30 | all 16 |
| 63 | 0x3F | Fread | 33 | AR BATCHMON CCD GLOBS HCC JAS LD MAKE NM SIZE SSED SZADB TOP TOP123 |
| 64 | 0x40 | Fwrite | 40 | AR BATCHMON CC CCD ECHO GLOBS HCC JAS LD MAKE NM SIZE SSED TOP TOP123 |
| 65 | 0x41 | Fdelete | 32 | all 16 |
| 66 | 0x42 | Fseek | 61 | all 16 |
| 67 | 0x43 | Fattrib | 4 | HCC JAS TOP TOP123 |
| 71 | 0x47 | Dgetpath | 2 | HCC SSED |
| 72 | 0x48 | Malloc | 39 | all 16 |
| 73 | 0x49 | Mfree | 11 | CC CCD HCC JAS LD MAKE SSED TOP TOP123 |
| 75 | 0x4B | Pexec | 5 | BATCHMON CC CCD MAKE SZADB |
| 76 | 0x4C | Pterm | 7 | BATCHMON HCC |
| 78 | 0x4E | Fsfirst | 21 | all 16 |
| 79 | 0x4F | Fsnext | 1 | MAKE |
| 86 | 0x56 | Frename | 8 | AR CC CCD GLOBS SSED TOP TOP123 |
| 87 | 0x57 | Fdatime | 1 | MAKE |
| 255 | 0xFF | Pdomain | 4 | HCC JAS TOP TOP123 |

`Mshrink` (74) and `Pterm` (76) additionally appear as **inline traps in the crt0** of
every binary, so they must work before any `jsr` dispatcher call happens.

## BIOS (`trap #13`) — 3 functions

| # | hex | name | sites | used by |
|---|---|---|---|---|
| 1 | 0x01 | Bconstat | 3 | BATCHMON |
| 2 | 0x02 | Bconin | 3 | BATCHMON |
| 3 | 0x03 | Bconout | 121 | BATCHMON CCD GLOBS HCC JAS LD MAKE NM SSED TOP |

Only console device 2 (`CON:`) is ever touched, and only `BATCHMON` reads from it. No `Rwabs`,
`Getbpb`, `Mediach`, `Drvmap` or `Kbshift` anywhere; `Setexc` only in `SZADB`, listed at the end.

## XBIOS (`trap #14`) — 2 functions

| # | hex | name | sites | used by |
|---|---|---|---|---|
| 23 | 0x17 | Gettime | 3 | MAKE |
| 38 | 0x26 | Supexec | 4 | HCC JAS TOP TOP123 |

`Supexec` is the HSC binaries' MiNT probe, described in their section below. The only other XBIOS
use in the tree is `SZADB`'s screen and palette handling, at the end.

## AES / VDI (`trap #2`)

**Not used at all.** The dLibs `gem()` binding is linked into every binary but has zero
call sites.

## The HSC binaries (`tools/hsc`) — same crt0, a wider surface

`HCC.TTP`, `JAS.TTP` and `TOP.TTP`/`TOP123.TTP` are linked against the **same dLibs
`DSTART.S`**, with the four dispatchers in the same order and the same shape — pop the return
address to a static, trap, check the stack, return. They sit **eight bytes later**: `0x00D8`
gemdos, `0x00E2` bios, `0x00EC` xbios, `0x00F6` gem. (Anything keying on the stock
`0x00D0`/`0x00DA`/`0x00E4`/`0x00EE` would miss them; stemu traps on the instruction, so it does
not care.)

Everything in the GEMDOS table above still holds. These are the calls **only** the HSC builds make,
and they are the ones stemu had to grow to run the byte-identical compile — the stock set needs none
of them. All are implemented in `tools/stemu/os.c` **except `Pdomain`**, which is unreachable for the
reason below:

| # | hex | name | used by | why |
|---|---|---|---|---|
| 2 | 0x02 | Cconout | HCC, JAS, TOP, TOP123 | single-character console output |
| 42 | 0x2A | Tgetdate | HCC | stamping its output |
| 44 | 0x2C | Tgettime | HCC | " |
| 67 | 0x43 | Fattrib | HCC, JAS, TOP, TOP123 | file attributes |
| 71 | 0x47 | Dgetpath | HCC | its own working directory (also SSED, in the stock set) |
| 255 | 0xFF | Pdomain | HCC, JAS, TOP, TOP123 | **MiNT only** — see below |
| 38 | 0x26 | Supexec (XBIOS) | HCC, JAS, TOP, TOP123 | the cookie-jar walk below |

### The MiNT probe, and the one call stemu does not implement

Each HSC tool starts by looking for MiNT. It walks the **cookie jar** — the pointer at
`0x5A0` — for the `"MiNT"` cookie (`0x4D69_4E54`), and because `0x5A0` is protected low memory
it runs that walk through **XBIOS `Supexec` (38)**:

```
    pea     cookie_walk
    move.w  #38,-(sp)
    jsr     xbios              | Supexec(cookie_walk)
    addq.l  #6,sp
    tst.w   mint_version
    beq.s   done
    move.w  #255,-(sp)
    jsr     gemdos             | Pdomain() - switch to the MiNT domain
```

Two things follow for the emulator. **`Supexec` is required** — the claim below that these
tools are pure user mode is true of the stock thirteen and false of these, and `stemu/os.c`
implements XBIOS 38 for exactly this call. **`Pdomain` (GEMDOS 0xFF) is not implemented**, and
the only reason that has never mattered is that stemu's cookie jar is empty: the pointer at
`0x5A0` reads zero, no `"MiNT"` cookie is ever found, and the `beq` skips the call. Populate a
cookie jar one day and the tools will call GEMDOS 0xFF and hit `unimplemented GEMDOS call`.

## What `tools/stemu` actually implements

This page is the specification; `tools/stemu/os.c` is the implementation, and the two can be diffed.
It dispatches **28 GEMDOS**, **4 BIOS** and **2 XBIOS** functions, and the comparison against the
call census above comes out as follows.

**Every call the tools make is implemented, with exactly one exception.**

| | |
|---|---|
| used and implemented | all of the GEMDOS, BIOS and XBIOS functions in the tables above |
| used, **not** implemented | `Pdomain` (GEMDOS 255) — 4 sites, one per HSC binary |

`Pdomain` has never mattered because it is unreachable: stemu's cookie jar is empty, the `"MiNT"`
cookie is never found, and the `beq` after the probe skips the call. Populate a cookie jar and it
becomes `unimplemented GEMDOS call` — the one thing on this page that would break the build.

**Two functions are implemented that no call site anywhere reaches**, and neither is dead weight:

| function | why it is there |
|---|---|
| `Mshrink` (74) | the crt0 executes it as an **inline trap**, not through a dispatcher, so the call-site scan cannot see it — and it has to work before the first `jsr` in the program |
| `Pterm0` (0) | the other exit path: nothing here takes it (the crt0 exits through `Pterm`, 76, which *is* in the table above), but it costs one case |

Three more — `Dsetdrv` (14), `Bconstat` (1), `Bconin` (2) — are called only by `BATCHMON`, which is
in the tree but which stemu never runs; they cost nothing and would be needed the moment anyone
scripted a build through it.

`Setexc` (BIOS 5) is implemented too. Only `SZADB` calls it, and the debugger is out of scope, so
that one is genuinely spare.

## Other emulator-relevant findings

- **Pure user mode — in the stock thirteen.** No `Super`/`Supexec`, no `move to/from SR`, no
  `rte`, no `usp` manipulation anywhere in them. **The HSC binaries do call `Supexec`**, once
  each, for the MiNT probe above.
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
- **Open handles are not a small number.** `LD` opens every object in its `-f` response file
  and keeps them all open, so the ceiling is the size of the link, not a fixed working set.
  stemu's handle table was 64 (58 usable) and the link outgrew it the moment the archive
  members were listed individually — the failure surfaces as `Cant open <file>` from LD, which
  reads like a missing file rather than an exhausted table. It is 256 now
  (`MAX_HANDLES` in `tools/stemu/stemu.h`).

## For the SZADB debugger (out of scope)

`szadb` is Don Dugger's and Johann Ruegg's, per the Disk Release `README`. Were it ever needed,
`SZADB.TTP` additionally uses GEMDOS `Crawcin`(7) and `Cconis`(11),
BIOS `Setexc`(5), and XBIOS `Physbase`(2), `Getrez`(4), `Setscreen`(5), `Setcolor`(7) —
and genuinely executes `move An,usp` / `rte` at TEXT `0x44E8`–`0x4510` to context-switch
into the debuggee. Its dispatchers sit at `0x00F8`/`0x0102`/`0x010C` rather than the stock
`0x00D0`/`0x00DA`/`0x00E4` or the HSC `0x00D8`/`0x00E2`/`0x00EC`.
